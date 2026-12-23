#include <stdint.h>

#include <dangling/audio/audio.h>
#include <dangling/core/err.h>
#include <dangling/core/macros.h>
#include <dangling/io/file.h>
#include <dangling/mem/alloc.h>
#include <dangling/mem/secure.h>
#include <dangling/str/str.h>
#include <dangling/thread/sync.h>

#define LDG_AUDIO_WAV_CHUNK_HDR 8
#define LDG_AUDIO_WAV_FMT_MIN 16
#define LDG_AUDIO_WAV_FMT_PCM 1
#define LDG_AUDIO_WAV_FMT_EXTENSIBLE 0xFFFE
#define LDG_AUDIO_WAV_FMT_EXT_MIN 40
#define LDG_AUDIO_WAV_FMT_CB_OFF 16
#define LDG_AUDIO_WAV_FMT_CB_MIN 22
#define LDG_AUDIO_WAV_FMT_VALID_DEPTH_OFF 18
#define LDG_AUDIO_WAV_FMT_SUBFORMAT_OFF 24
#define LDG_AUDIO_WAV_GUID_TAIL0_OFF 4
#define LDG_AUDIO_WAV_GUID_TAIL1_OFF 8
#define LDG_AUDIO_WAV_GUID_TAIL2_OFF 12
#define LDG_AUDIO_WAV_GUID_TAIL0 0x00100000
#define LDG_AUDIO_WAV_GUID_TAIL1 0xAA000080
#define LDG_AUDIO_WAV_GUID_TAIL2 0x719B3800
#define LDG_AUDIO_WAV_SCAN_MAX 1024
#define LDG_AUDIO_WAV_BIT_DEPTH_MIN 8
#define LDG_AUDIO_WAV_BIT_DEPTH_MAX 32
#define LDG_AUDIO_WAV_CHANNEL_MAX 8
#define LDG_AUDIO_WAV_RATE_MIN 1000
#define LDG_AUDIO_WAV_RATE_MAX 384000
#define LDG_AUDIO_WAV_TAG_SIZE 4
#define LDG_AUDIO_WAV_BODY_OFF 12
#define LDG_AUDIO_WAV_PUDDING_MASK 1
#define LDG_AUDIO_WAV_CHANNEL_OFF 2
#define LDG_AUDIO_WAV_RATE_OFF 4
#define LDG_AUDIO_WAV_DEPTH_OFF 14
#define LDG_AUDIO_PLAY_VOL_UNITY 1.0
#define LDG_AUDIO_PLAY_NONE 0
#define LDG_AUDIO_PLAY_NO_MODE 0
#define LDG_AUDIO_PLAY_STEP 1
#define LDG_AUDIO_PLAY_ONE_TRACK 1
#define LDG_AUDIO_WAV_RIFF_OFF 0
#define LDG_AUDIO_WAV_RIFF_SIZE_OFF 4
#define LDG_AUDIO_WAV_WAVE_OFF 8
#define LDG_AUDIO_WAV_FMT_TAG_OFF 12
#define LDG_AUDIO_WAV_FMT_SIZE_OFF 16
#define LDG_AUDIO_WAV_FMT_CODE_OFF 20
#define LDG_AUDIO_WAV_FMT_CH_OFF 22
#define LDG_AUDIO_WAV_FMT_RATE_OFF 24
#define LDG_AUDIO_WAV_FMT_BYTE_RATE_OFF 28
#define LDG_AUDIO_WAV_FMT_ALIGN_OFF 32
#define LDG_AUDIO_WAV_FMT_DEPTH_OFF 34
#define LDG_AUDIO_WAV_DATA_TAG_OFF 36
#define LDG_AUDIO_WAV_DATA_SIZE_OFF 40
#define LDG_AUDIO_WAV_RIFF_ADJ 36
#define LDG_AUDIO_WAV_HDR_SIZE 44

typedef struct ldg_audio_play_track
{
    char path[LDG_AUDIO_PLAY_PATH_MAX];
    const ldg_byte_t *raw;
    uint64_t data_off;
    uint64_t data_size;
    uint64_t frame_cunt;
    uint32_t rate;
    uint16_t channel_cunt;
    uint16_t bit_depth;
} ldg_audio_play_track_t;

struct ldg_audio_play
{
    ldg_audio_play_track_t track[LDG_AUDIO_PLAY_TRACK_MAX];
    ldg_audio_play_track_t *curr;
    ldg_io_file_t *file;
    ldg_audio_dev_t *dev;
    ldg_mut_t mut;
    uint64_t frame_pos;
    double vol;
    uint32_t track_cunt;
    uint32_t track_idx;
    uint32_t frame_size;
    ldg_audio_play_state_t state;
    uint8_t loop;
    uint8_t is_init;
    uint8_t pudding[6];
};

static uint32_t wav_dword_get(const uint8_t *raw)
{
    return (uint32_t)raw[0] | ((uint32_t)raw[1] << 8) | ((uint32_t)raw[2] << 16) | ((uint32_t)raw[3] << 24);
}

static uint16_t wav_word_get(const uint8_t *raw)
{
    return (uint16_t)((uint32_t)raw[0] | ((uint32_t)raw[1] << 8));
}

static void wav_dword_put(uint8_t *raw, uint32_t val)
{
    raw[0] = (uint8_t)(val & UINT8_MAX);
    raw[1] = (uint8_t)((val >> 8) & UINT8_MAX);
    raw[2] = (uint8_t)((val >> 16) & UINT8_MAX);
    raw[3] = (uint8_t)((val >> 24) & UINT8_MAX);
}

static void wav_word_put(uint8_t *raw, uint16_t val)
{
    raw[0] = (uint8_t)(val & UINT8_MAX);
    raw[1] = (uint8_t)(((uint32_t)val >> 8) & UINT8_MAX);
}

static void wav_tag_put(uint8_t *raw, const char *tag)
{
    uint32_t idx = 0;

    for (idx = 0; idx < LDG_AUDIO_WAV_TAG_SIZE; idx++) { raw[idx] = (uint8_t)tag[idx]; }
}

static uint8_t wav_tag_match_is(const uint8_t *raw, const char *tag)
{
    uint32_t idx = 0;

    for (idx = 0; idx < LDG_AUDIO_WAV_TAG_SIZE; idx++) { if (raw[idx] != (uint8_t)tag[idx]) { return LDG_TRUTH_FALSE; } }

    return LDG_TRUTH_TRUE;
}

static uint8_t wav_guid_tail_match_is(const uint8_t *guid)
{
    if (LDG_UNLIKELY(!guid)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (wav_dword_get(guid + LDG_AUDIO_WAV_GUID_TAIL0_OFF) != LDG_AUDIO_WAV_GUID_TAIL0) { return LDG_TRUTH_FALSE; }

    if (wav_dword_get(guid + LDG_AUDIO_WAV_GUID_TAIL1_OFF) != LDG_AUDIO_WAV_GUID_TAIL1) { return LDG_TRUTH_FALSE; }

    if (wav_dword_get(guid + LDG_AUDIO_WAV_GUID_TAIL2_OFF) != LDG_AUDIO_WAV_GUID_TAIL2) { return LDG_TRUTH_FALSE; }

    return LDG_TRUTH_TRUE;
}

static uint32_t wav_fmt_parse(const uint8_t *raw, uint64_t size, ldg_audio_play_track_t *track)
{
    uint32_t code = 0;
    uint16_t valid_depth = 0;

    if (LDG_UNLIKELY(size < LDG_AUDIO_WAV_FMT_MIN)) { return LDG_ERR_IO_FMT; }

    code = (uint32_t)wav_word_get(raw);

    if (code == LDG_AUDIO_WAV_FMT_EXTENSIBLE)
    {
        if (LDG_UNLIKELY(size < LDG_AUDIO_WAV_FMT_EXT_MIN)) { return LDG_ERR_IO_FMT; }

        if (LDG_UNLIKELY(wav_word_get(raw + LDG_AUDIO_WAV_FMT_CB_OFF) < LDG_AUDIO_WAV_FMT_CB_MIN)) { return LDG_ERR_IO_FMT; }

        if (LDG_UNLIKELY(wav_guid_tail_match_is(raw + LDG_AUDIO_WAV_FMT_SUBFORMAT_OFF) != LDG_TRUTH_TRUE)) { return LDG_ERR_UNSUPPORTED; }

        code = wav_dword_get(raw + LDG_AUDIO_WAV_FMT_SUBFORMAT_OFF);
        valid_depth = wav_word_get(raw + LDG_AUDIO_WAV_FMT_VALID_DEPTH_OFF);
    }

    if (LDG_UNLIKELY(code != LDG_AUDIO_WAV_FMT_PCM)) { return LDG_ERR_UNSUPPORTED; }

    track->channel_cunt = wav_word_get(raw + LDG_AUDIO_WAV_CHANNEL_OFF);
    track->rate = wav_dword_get(raw + LDG_AUDIO_WAV_RATE_OFF);
    track->bit_depth = wav_word_get(raw + LDG_AUDIO_WAV_DEPTH_OFF);

    if (LDG_UNLIKELY(track->channel_cunt == 0 || track->channel_cunt > LDG_AUDIO_WAV_CHANNEL_MAX)) { return LDG_ERR_UNSUPPORTED; }

    if (LDG_UNLIKELY(track->rate < LDG_AUDIO_WAV_RATE_MIN || track->rate > LDG_AUDIO_WAV_RATE_MAX)) { return LDG_ERR_UNSUPPORTED; }

    if (LDG_UNLIKELY(track->bit_depth < LDG_AUDIO_WAV_BIT_DEPTH_MIN || track->bit_depth > LDG_AUDIO_WAV_BIT_DEPTH_MAX)) { return LDG_ERR_UNSUPPORTED; }

    if (LDG_UNLIKELY((track->bit_depth % LDG_AUDIO_WAV_BIT_DEPTH_MIN) != 0)) { return LDG_ERR_UNSUPPORTED; }

    if (LDG_UNLIKELY(valid_depth != 0 && valid_depth != track->bit_depth)) { return LDG_ERR_UNSUPPORTED; }

    return LDG_ERR_AOK;
}

static uint32_t wav_track_parse(const char *path, ldg_audio_play_track_t *track)
{
    uint8_t hdr[LDG_AUDIO_WAV_CHUNK_HDR] = LDG_ARR_ZERO_INIT;
    uint8_t fmt[LDG_AUDIO_WAV_SCAN_MAX] = LDG_ARR_ZERO_INIT;
    ldg_io_file_t *file = 0x0;
    ldg_io_info_t info = LDG_STRUCT_ZERO_INIT;
    uint64_t rd_cunt = 0;
    uint64_t off = 0;
    uint64_t chunk_size = 0;
    uint64_t frame_size = 0;
    uint32_t ret = 0;
    uint8_t fmt_seen = LDG_TRUTH_FALSE;

    track->raw = 0x0;

    ret = ldg_io_path_info_get(path, &info);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = ldg_io_file_open(path, LDG_IO_RD_ONLY, LDG_AUDIO_PLAY_NO_MODE, &file);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = ldg_io_file_rd(file, hdr, LDG_AUDIO_WAV_CHUNK_HDR, &rd_cunt);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK || rd_cunt != LDG_AUDIO_WAV_CHUNK_HDR || wav_tag_match_is(hdr, "RIFF") != LDG_TRUTH_TRUE))
    {
        ldg_io_file_close(file);
        return LDG_ERR_IO_FMT;
    }

    ret = ldg_io_file_rd(file, hdr, LDG_AUDIO_WAV_TAG_SIZE, &rd_cunt);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK || rd_cunt != LDG_AUDIO_WAV_TAG_SIZE || wav_tag_match_is(hdr, "WAVE") != LDG_TRUTH_TRUE))
    {
        ldg_io_file_close(file);
        return LDG_ERR_IO_FMT;
    }

    off = LDG_AUDIO_WAV_BODY_OFF;
    while (off + LDG_AUDIO_WAV_CHUNK_HDR <= info.size)
    {
        ret = ldg_io_file_seek(file, off, LDG_IO_SEEK_START);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { break; }

        ret = ldg_io_file_rd(file, hdr, LDG_AUDIO_WAV_CHUNK_HDR, &rd_cunt);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK || rd_cunt != LDG_AUDIO_WAV_CHUNK_HDR)) { break; }

        chunk_size = (uint64_t)wav_dword_get(hdr + LDG_AUDIO_WAV_TAG_SIZE);
        off = off + LDG_AUDIO_WAV_CHUNK_HDR;

        if (wav_tag_match_is(hdr, "fmt ") == LDG_TRUTH_TRUE)
        {
            if (chunk_size > LDG_AUDIO_WAV_SCAN_MAX) { chunk_size = LDG_AUDIO_WAV_SCAN_MAX; }

            ret = ldg_io_file_rd(file, fmt, chunk_size, &rd_cunt);
            if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { break; }

            ret = wav_fmt_parse(fmt, rd_cunt, track);
            if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
            {
                ldg_io_file_close(file);
                return ret;
            }

            fmt_seen = LDG_TRUTH_TRUE;
        }
        else if (wav_tag_match_is(hdr, "data") == LDG_TRUTH_TRUE)
        {
            track->data_off = off;
            track->data_size = chunk_size;
            if (track->data_off + track->data_size > info.size) { track->data_size = info.size - track->data_off; }

            break;
        }

        off = off + chunk_size + (chunk_size & LDG_AUDIO_WAV_PUDDING_MASK);
    }

    ldg_io_file_close(file);

    if (LDG_UNLIKELY(fmt_seen != LDG_TRUTH_TRUE || track->data_size == 0)) { return LDG_ERR_IO_FMT; }

    frame_size = (uint64_t)track->channel_cunt * ((uint64_t)track->bit_depth / LDG_AUDIO_WAV_BIT_DEPTH_MIN);
    if (LDG_UNLIKELY(frame_size == 0)) { return LDG_ERR_IO_FMT; }

    track->frame_cunt = track->data_size / frame_size;
    if (LDG_UNLIKELY(track->frame_cunt == 0)) { return LDG_ERR_IO_FMT; }

    return ldg_str_rbrcpy(track->path, path, LDG_AUDIO_PLAY_PATH_MAX);
}

static uint32_t wav_mem_parse(const ldg_byte_t *raw, uint64_t size, ldg_audio_play_track_t *track)
{
    uint64_t off = 0;
    uint64_t chunk_size = 0;
    uint64_t frame_size = 0;
    uint32_t ret = 0;
    uint8_t fmt_seen = LDG_TRUTH_FALSE;

    track->raw = 0x0;
    track->path[0] = LDG_STR_TERM;
    track->data_off = 0;
    track->data_size = 0;

    if (LDG_UNLIKELY(size < LDG_AUDIO_WAV_BODY_OFF)) { return LDG_ERR_IO_FMT; }

    if (LDG_UNLIKELY(wav_tag_match_is(raw, "RIFF") != LDG_TRUTH_TRUE)) { return LDG_ERR_IO_FMT; }

    if (LDG_UNLIKELY(wav_tag_match_is(raw + LDG_AUDIO_WAV_CHUNK_HDR, "WAVE") != LDG_TRUTH_TRUE)) { return LDG_ERR_IO_FMT; }

    off = LDG_AUDIO_WAV_BODY_OFF;
    while (off + LDG_AUDIO_WAV_CHUNK_HDR <= size)
    {
        chunk_size = (uint64_t)wav_dword_get(raw + off + LDG_AUDIO_WAV_TAG_SIZE);

        if (wav_tag_match_is(raw + off, "fmt ") == LDG_TRUTH_TRUE)
        {
            if (LDG_UNLIKELY(off + LDG_AUDIO_WAV_CHUNK_HDR + chunk_size > size)) { return LDG_ERR_IO_FMT; }

            ret = wav_fmt_parse(raw + off + LDG_AUDIO_WAV_CHUNK_HDR, chunk_size, track);
            if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

            fmt_seen = LDG_TRUTH_TRUE;
        }
        else if (wav_tag_match_is(raw + off, "data") == LDG_TRUTH_TRUE)
        {
            track->data_off = off + LDG_AUDIO_WAV_CHUNK_HDR;
            track->data_size = chunk_size;
            if (track->data_off + track->data_size > size) { track->data_size = size - track->data_off; }

            break;
        }

        off = off + LDG_AUDIO_WAV_CHUNK_HDR + chunk_size + (chunk_size & LDG_AUDIO_WAV_PUDDING_MASK);
    }

    if (LDG_UNLIKELY(fmt_seen != LDG_TRUTH_TRUE || track->data_size == 0)) { return LDG_ERR_IO_FMT; }

    frame_size = (uint64_t)track->channel_cunt * ((uint64_t)track->bit_depth / LDG_AUDIO_WAV_BIT_DEPTH_MIN);
    if (LDG_UNLIKELY(frame_size == 0)) { return LDG_ERR_IO_FMT; }

    track->frame_cunt = track->data_size / frame_size;
    if (LDG_UNLIKELY(track->frame_cunt == 0)) { return LDG_ERR_IO_FMT; }

    track->raw = raw;

    return LDG_ERR_AOK;
}

static uint32_t play_track_ld(ldg_audio_play_t *play, uint32_t track_idx)
{
    ldg_audio_play_track_t *track = 0x0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(track_idx >= play->track_cunt)) { return LDG_ERR_BOUNDS; }

    if (play->file != 0x0)
    {
        ldg_io_file_close(play->file);
        play->file = 0x0;
    }

    track = &play->track[track_idx];

    if (track->raw != 0x0)
    {
        play->curr = track;
        play->track_idx = track_idx;
        play->frame_pos = LDG_AUDIO_PLAY_NONE;

        return LDG_ERR_AOK;
    }

    ret = ldg_io_file_open(track->path, LDG_IO_RD_ONLY, LDG_AUDIO_PLAY_NO_MODE, &play->file);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = ldg_io_file_seek(play->file, track->data_off, LDG_IO_SEEK_START);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
    {
        ldg_io_file_close(play->file);
        play->file = 0x0;
        return ret;
    }

    play->curr = track;
    play->track_idx = track_idx;
    play->frame_pos = LDG_AUDIO_PLAY_NONE;

    return LDG_ERR_AOK;
}

static uint32_t play_sink_release(ldg_audio_play_t *play)
{
    uint32_t ret = 0;

    if (play->state == LDG_AUDIO_PLAY_STATE_IDLE) { return LDG_ERR_AOK; }

    if (play->dev != 0x0)
    {
        ret = ldg_audio_sink_pcm_src_set(play->dev, 0x0, 0x0);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

        ret = ldg_audio_sink_pcm_close(play->dev);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }
    }

    play->dev = 0x0;
    play->state = LDG_AUDIO_PLAY_STATE_IDLE;

    return LDG_ERR_AOK;
}

static uint32_t play_dev_ck(const ldg_audio_play_t *play, const ldg_audio_dev_t *dev)
{
    if (LDG_UNLIKELY(!play)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(play->is_init != LDG_TRUTH_TRUE)) { return LDG_ERR_NOT_INIT; }

    if (LDG_UNLIKELY(play->state != LDG_AUDIO_PLAY_STATE_IDLE && dev != play->dev)) { return LDG_ERR_FUNC_ARG_INVALID; }

    return LDG_ERR_AOK;
}

static uint32_t play_pull_cb(void *user, void *buff, uint32_t frame_cunt, uint32_t *out_cunt)
{
    ldg_audio_play_t *play = (ldg_audio_play_t *)user;

    if (LDG_UNLIKELY(!play || !out_cunt)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out_cunt = LDG_AUDIO_PLAY_NONE;

    if (LDG_UNLIKELY(play->frame_size == 0)) { return LDG_ERR_NOT_INIT; }

    return ldg_audio_play_frames_pull(play, buff, (uint64_t)frame_cunt * play->frame_size, play->frame_size, out_cunt);
}

uint32_t ldg_audio_play_create(ldg_audio_play_t **out)
{
    ldg_audio_play_t *play = 0x0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0x0;

    ret = ldg_mem_alloc(sizeof(ldg_audio_play_t), (void **)&play);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = ldg_mem_secure_zero(play, sizeof(ldg_audio_play_t));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
    {
        ldg_mem_dealloc(play);
        return ret;
    }

    ret = ldg_mut_init(&play->mut, LDG_TRUTH_FALSE);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
    {
        ldg_mem_dealloc(play);
        return ret;
    }

    play->vol = LDG_AUDIO_PLAY_VOL_UNITY;
    play->is_init = LDG_TRUTH_TRUE;

    *out = play;

    return LDG_ERR_AOK;
}

uint32_t ldg_audio_play_destroy(ldg_audio_play_t *play)
{
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!play)) { return LDG_ERR_FUNC_ARG_NULL; }

    ret = ldg_audio_play_close(play, play->dev);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = ldg_mut_destroy(&play->mut);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    play->is_init = LDG_TRUTH_FALSE;

    return ldg_mem_dealloc(play);
}

uint32_t ldg_audio_play_list_open(ldg_audio_play_t *play, const char *const *path, uint32_t cunt)
{
    uint32_t ret = 0;
    uint32_t idx = 0;

    if (LDG_UNLIKELY(!play || !path)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(play->is_init != LDG_TRUTH_TRUE)) { return LDG_ERR_NOT_INIT; }

    if (LDG_UNLIKELY(cunt == 0 || cunt > LDG_AUDIO_PLAY_TRACK_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    ret = play_sink_release(play);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = ldg_mut_lock(&play->mut);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (play->file != 0x0)
    {
        ldg_io_file_close(play->file);
        play->file = 0x0;
    }

    play->curr = 0x0;
    play->track_cunt = LDG_AUDIO_PLAY_NONE;
    play->track_idx = LDG_AUDIO_PLAY_NONE;
    play->frame_pos = LDG_AUDIO_PLAY_NONE;
    play->state = LDG_AUDIO_PLAY_STATE_IDLE;

    for (idx = 0; idx < cunt; idx++)
    {
        if (LDG_UNLIKELY(!path[idx]))
        {
            ldg_mut_unlock(&play->mut);
            return LDG_ERR_FUNC_ARG_NULL;
        }

        ret = wav_track_parse(path[idx], &play->track[idx]);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
        {
            ldg_mut_unlock(&play->mut);
            return ret;
        }

        play->track_cunt = idx + LDG_AUDIO_PLAY_STEP;
    }

    ret = play_track_ld(play, LDG_AUDIO_PLAY_NONE);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
    {
        ldg_mut_unlock(&play->mut);
        return ret;
    }

    return ldg_mut_unlock(&play->mut);
}

uint32_t ldg_audio_play_open(ldg_audio_play_t *play, const char *path)
{
    if (LDG_UNLIKELY(!path)) { return LDG_ERR_FUNC_ARG_NULL; }

    return ldg_audio_play_list_open(play, &path, LDG_AUDIO_PLAY_ONE_TRACK);
}

uint32_t ldg_audio_wav_wrap(const ldg_byte_t *pcm, uint64_t pcm_size, uint32_t rate, uint16_t channel_cunt, uint16_t bit_depth, ldg_byte_t *out, uint64_t out_cap, uint64_t *out_size)
{
    uint64_t total = 0;
    uint64_t blk_align = 0;
    uint64_t byte_rate = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!pcm || !out || !out_size)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out_size = 0;

    if (LDG_UNLIKELY(pcm_size == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(pcm_size > UINT32_MAX)) { return LDG_ERR_OVERFLOW; }

    if (LDG_UNLIKELY(channel_cunt == 0 || channel_cunt > LDG_AUDIO_WAV_CHANNEL_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(rate < LDG_AUDIO_WAV_RATE_MIN || rate > LDG_AUDIO_WAV_RATE_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(bit_depth < LDG_AUDIO_WAV_BIT_DEPTH_MIN || bit_depth > LDG_AUDIO_WAV_BIT_DEPTH_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY((bit_depth % LDG_AUDIO_WAV_BIT_DEPTH_MIN) != 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    total = LDG_AUDIO_WAV_HDR_SIZE + pcm_size;
    *out_size = total;

    if (LDG_UNLIKELY(out_cap < total)) { return LDG_ERR_OVERFLOW; }

    blk_align = (uint64_t)channel_cunt * ((uint64_t)bit_depth / LDG_AUDIO_WAV_BIT_DEPTH_MIN);
    byte_rate = (uint64_t)rate * blk_align;

    wav_tag_put(out + LDG_AUDIO_WAV_RIFF_OFF, "RIFF");
    wav_dword_put(out + LDG_AUDIO_WAV_RIFF_SIZE_OFF, (uint32_t)(LDG_AUDIO_WAV_RIFF_ADJ + pcm_size));
    wav_tag_put(out + LDG_AUDIO_WAV_WAVE_OFF, "WAVE");
    wav_tag_put(out + LDG_AUDIO_WAV_FMT_TAG_OFF, "fmt ");
    wav_dword_put(out + LDG_AUDIO_WAV_FMT_SIZE_OFF, LDG_AUDIO_WAV_FMT_MIN);
    wav_word_put(out + LDG_AUDIO_WAV_FMT_CODE_OFF, LDG_AUDIO_WAV_FMT_PCM);
    wav_word_put(out + LDG_AUDIO_WAV_FMT_CH_OFF, channel_cunt);
    wav_dword_put(out + LDG_AUDIO_WAV_FMT_RATE_OFF, rate);
    wav_dword_put(out + LDG_AUDIO_WAV_FMT_BYTE_RATE_OFF, (uint32_t)byte_rate);
    wav_word_put(out + LDG_AUDIO_WAV_FMT_ALIGN_OFF, (uint16_t)blk_align);
    wav_word_put(out + LDG_AUDIO_WAV_FMT_DEPTH_OFF, bit_depth);
    wav_tag_put(out + LDG_AUDIO_WAV_DATA_TAG_OFF, "data");
    wav_dword_put(out + LDG_AUDIO_WAV_DATA_SIZE_OFF, (uint32_t)pcm_size);

    ret = ldg_mem_secure_cpy(out + LDG_AUDIO_WAV_HDR_SIZE, pcm, pcm_size);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    return LDG_ERR_AOK;
}

uint32_t ldg_audio_wav_unwrap(const ldg_byte_t *raw, uint64_t size, ldg_audio_wav_info_t *out)
{
    ldg_audio_play_track_t track = LDG_STRUCT_ZERO_INIT;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!raw || !out)) { return LDG_ERR_FUNC_ARG_NULL; }

    ret = ldg_mem_secure_zero(out, sizeof(ldg_audio_wav_info_t));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(size == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    ret = wav_mem_parse(raw, size, &track);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    out->data_off = track.data_off;
    out->data_size = track.data_size;
    out->frame_cunt = track.frame_cunt;
    out->rate = track.rate;
    out->channel_cunt = track.channel_cunt;
    out->bit_depth = track.bit_depth;

    return LDG_ERR_AOK;
}

uint32_t ldg_audio_play_mem_open(ldg_audio_play_t *play, const ldg_byte_t *raw, uint64_t size)
{
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!play || !raw)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(play->is_init != LDG_TRUTH_TRUE)) { return LDG_ERR_NOT_INIT; }

    if (LDG_UNLIKELY(size == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    ret = play_sink_release(play);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = ldg_mut_lock(&play->mut);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (play->file != 0x0)
    {
        ldg_io_file_close(play->file);
        play->file = 0x0;
    }

    play->curr = 0x0;
    play->track_cunt = LDG_AUDIO_PLAY_NONE;
    play->track_idx = LDG_AUDIO_PLAY_NONE;
    play->frame_pos = LDG_AUDIO_PLAY_NONE;
    play->state = LDG_AUDIO_PLAY_STATE_IDLE;

    ret = wav_mem_parse(raw, size, &play->track[LDG_AUDIO_PLAY_NONE]);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
    {
        ldg_mut_unlock(&play->mut);
        return ret;
    }

    play->track_cunt = LDG_AUDIO_PLAY_ONE_TRACK;

    ret = play_track_ld(play, LDG_AUDIO_PLAY_NONE);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
    {
        ldg_mut_unlock(&play->mut);
        return ret;
    }

    return ldg_mut_unlock(&play->mut);
}

uint32_t ldg_audio_play_fmt_get(ldg_audio_play_t *play, uint32_t *out_rate, uint16_t *out_channel_cunt, uint16_t *out_bit_depth)
{
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!play || !out_rate || !out_channel_cunt || !out_bit_depth)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out_rate = LDG_AUDIO_PLAY_NONE;
    *out_channel_cunt = LDG_AUDIO_PLAY_NONE;
    *out_bit_depth = LDG_AUDIO_PLAY_NONE;

    if (LDG_UNLIKELY(play->is_init != LDG_TRUTH_TRUE)) { return LDG_ERR_NOT_INIT; }

    ret = ldg_mut_lock(&play->mut);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(!play->curr))
    {
        ldg_mut_unlock(&play->mut);
        return LDG_ERR_EMPTY;
    }

    *out_rate = play->curr->rate;
    *out_channel_cunt = play->curr->channel_cunt;
    *out_bit_depth = play->curr->bit_depth;

    return ldg_mut_unlock(&play->mut);
}

uint32_t ldg_audio_play_frames_pull(ldg_audio_play_t *play, void *buff, uint64_t buff_size, uint32_t expect_frame_size, uint32_t *out_cunt)
{
    uint64_t frame_size = 0;
    uint64_t frame_cunt = 0;
    uint64_t want = 0;
    uint64_t remain = 0;
    uint64_t rd_size = 0;
    uint64_t rd_cunt = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!play || !buff || !out_cunt)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out_cunt = LDG_AUDIO_PLAY_NONE;
    if (LDG_UNLIKELY(expect_frame_size == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    frame_cunt = buff_size / expect_frame_size;
    if (LDG_UNLIKELY(frame_cunt == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (frame_cunt > UINT32_MAX) { frame_cunt = UINT32_MAX; }

    if (LDG_UNLIKELY(play->is_init != LDG_TRUTH_TRUE)) { return LDG_ERR_NOT_INIT; }

    ret = ldg_mut_lock(&play->mut);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (play->state != LDG_AUDIO_PLAY_STATE_PLAYING || !play->curr)
    {
        ldg_mut_unlock(&play->mut);
        return LDG_ERR_AGAIN;
    }

    if (play->curr->raw == 0x0 && !play->file)
    {
        ldg_mut_unlock(&play->mut);
        return LDG_ERR_AGAIN;
    }

    frame_size = (uint64_t)play->curr->channel_cunt * ((uint64_t)play->curr->bit_depth / LDG_AUDIO_WAV_BIT_DEPTH_MIN);

    if (frame_size != expect_frame_size)
    {
        ldg_mut_unlock(&play->mut);
        return LDG_ERR_UNSUPPORTED;
    }

    remain = play->curr->frame_cunt - play->frame_pos;
    want = frame_cunt;
    if (want > remain) { want = remain; }

    if (want == 0)
    {
        ldg_mut_unlock(&play->mut);
        return LDG_ERR_EOF;
    }

    rd_size = want * frame_size;
    if (LDG_UNLIKELY(rd_size > buff_size))
    {
        ldg_mut_unlock(&play->mut);
        return LDG_ERR_OVERFLOW;
    }

    if (play->curr->raw != 0x0)
    {
        rd_cunt = rd_size;

        ret = ldg_mem_secure_cpy(buff, play->curr->raw + play->curr->data_off + (play->frame_pos * frame_size), rd_cunt);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
        {
            ldg_mut_unlock(&play->mut);
            return ret;
        }
    }
    else
    {
        ret = ldg_io_file_rd(play->file, buff, rd_size, &rd_cunt);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
        {
            ldg_mut_unlock(&play->mut);
            return ret;
        }
    }

    *out_cunt = (uint32_t)(rd_cunt / frame_size);
    play->frame_pos = play->frame_pos + *out_cunt;

    return ldg_mut_unlock(&play->mut);
}

uint32_t ldg_audio_play_start(ldg_audio_play_t *play, ldg_audio_dev_t *dev)
{
    uint32_t rate = 0;
    uint32_t ret = 0;
    uint16_t channel_cunt = 0;
    uint16_t bit_depth = 0;

    ret = play_dev_ck(play, dev);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(!play->curr)) { return LDG_ERR_EMPTY; }

    if (play->state == LDG_AUDIO_PLAY_STATE_PAUSED)
    {
        if (play->dev != 0x0)
        {
            ret = ldg_audio_sink_pcm_pause_set(play->dev, LDG_TRUTH_FALSE);
            if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }
        }

        play->state = LDG_AUDIO_PLAY_STATE_PLAYING;
        return LDG_ERR_AOK;
    }

    if (play->state == LDG_AUDIO_PLAY_STATE_PLAYING) { return LDG_ERR_AOK; }

    ret = ldg_audio_play_fmt_get(play, &rate, &channel_cunt, &bit_depth);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    play->frame_size = (uint32_t)channel_cunt * ((uint32_t)bit_depth / LDG_AUDIO_WAV_BIT_DEPTH_MIN);
    play->dev = 0x0;

    if (dev == 0x0)
    {
        play->state = LDG_AUDIO_PLAY_STATE_PLAYING;
        return LDG_ERR_AOK;
    }

    ret = ldg_audio_sink_pcm_open(dev, rate, channel_cunt, bit_depth);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    play->dev = dev;
    play->state = LDG_AUDIO_PLAY_STATE_PLAYING;

    ret = ldg_audio_sink_pcm_src_set(dev, play_pull_cb, play);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
    {
        play->dev = 0x0;
        play->state = LDG_AUDIO_PLAY_STATE_IDLE;

        if (LDG_UNLIKELY(ldg_audio_sink_pcm_close(dev) != LDG_ERR_AOK)) { return LDG_ERR_AUDIO_NOT_AVAIL; }

        return ret;
    }

    if (play->vol < LDG_AUDIO_PLAY_VOL_UNITY)
    {
        ret = ldg_audio_sink_pcm_vol_set(dev, play->vol);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { LDG_ERRLOG_WARN("audio: player volume apply failed"); }
    }

    return LDG_ERR_AOK;
}

uint32_t ldg_audio_play_pause(ldg_audio_play_t *play, ldg_audio_dev_t *dev)
{
    uint32_t ret = 0;

    ret = play_dev_ck(play, dev);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (play->state != LDG_AUDIO_PLAY_STATE_PLAYING) { return LDG_ERR_AOK; }

    if (play->dev != 0x0)
    {
        ret = ldg_audio_sink_pcm_pause_set(play->dev, LDG_TRUTH_TRUE);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }
    }

    play->state = LDG_AUDIO_PLAY_STATE_PAUSED;

    return LDG_ERR_AOK;
}

uint32_t ldg_audio_play_stop(ldg_audio_play_t *play, ldg_audio_dev_t *dev)
{
    uint32_t ret = 0;

    ret = play_dev_ck(play, dev);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (play->state == LDG_AUDIO_PLAY_STATE_IDLE) { return LDG_ERR_AOK; }

    ret = play_sink_release(play);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = ldg_mut_lock(&play->mut);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = play_track_ld(play, play->track_idx);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
    {
        if (LDG_UNLIKELY(ldg_mut_unlock(&play->mut) != LDG_ERR_AOK)) { LDG_ERRLOG_WARN("audio: player unlock failed"); }

        return ret;
    }

    return ldg_mut_unlock(&play->mut);
}

uint32_t ldg_audio_play_track_set(ldg_audio_play_t *play, ldg_audio_dev_t *dev, uint32_t track_idx)
{
    ldg_audio_play_state_t was = LDG_AUDIO_PLAY_STATE_IDLE;
    uint32_t ret = 0;

    ret = play_dev_ck(play, dev);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(track_idx >= play->track_cunt)) { return LDG_ERR_BOUNDS; }

    was = play->state;

    ret = play_sink_release(play);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = ldg_mut_lock(&play->mut);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = play_track_ld(play, track_idx);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
    {
        if (LDG_UNLIKELY(ldg_mut_unlock(&play->mut) != LDG_ERR_AOK)) { LDG_ERRLOG_WARN("audio: player unlock failed"); }

        return ret;
    }

    ret = ldg_mut_unlock(&play->mut);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (was == LDG_AUDIO_PLAY_STATE_IDLE) { return LDG_ERR_AOK; }

    return ldg_audio_play_start(play, dev);
}

uint32_t ldg_audio_play_next(ldg_audio_play_t *play, ldg_audio_dev_t *dev)
{
    uint32_t tgt = 0;
    uint32_t ret = 0;

    ret = play_dev_ck(play, dev);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(play->track_cunt == 0)) { return LDG_ERR_EMPTY; }

    tgt = play->track_idx + LDG_AUDIO_PLAY_STEP;
    if (tgt >= play->track_cunt)
    {
        if (play->loop != LDG_TRUTH_TRUE) { return LDG_ERR_EOF; }

        tgt = LDG_AUDIO_PLAY_NONE;
    }

    return ldg_audio_play_track_set(play, dev, tgt);
}

uint32_t ldg_audio_play_prev(ldg_audio_play_t *play, ldg_audio_dev_t *dev)
{
    uint32_t tgt = 0;
    uint32_t ret = 0;

    ret = play_dev_ck(play, dev);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(play->track_cunt == 0)) { return LDG_ERR_EMPTY; }

    if (play->track_idx == 0)
    {
        if (play->loop != LDG_TRUTH_TRUE) { return LDG_ERR_BOUNDS; }

        tgt = play->track_cunt - LDG_AUDIO_PLAY_STEP;
    }
    else { tgt = play->track_idx - LDG_AUDIO_PLAY_STEP; }

    return ldg_audio_play_track_set(play, dev, tgt);
}

uint32_t ldg_audio_play_loop_set(ldg_audio_play_t *play, uint8_t loop)
{
    if (LDG_UNLIKELY(!play)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(loop > LDG_TRUTH_TRUE)) { return LDG_ERR_FUNC_ARG_INVALID; }

    play->loop = loop;

    return LDG_ERR_AOK;
}

uint32_t ldg_audio_play_vol_set(ldg_audio_play_t *play, ldg_audio_dev_t *dev, double vol)
{
    uint32_t ret = 0;

    ret = play_dev_ck(play, dev);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(vol < 0.0 || vol > LDG_AUDIO_PLAY_VOL_UNITY)) { return LDG_ERR_FUNC_ARG_INVALID; }

    play->vol = vol;

    if (play->state == LDG_AUDIO_PLAY_STATE_IDLE || play->dev == 0x0) { return LDG_ERR_AOK; }

    return ldg_audio_sink_pcm_vol_set(play->dev, vol);
}

uint32_t ldg_audio_play_vol_get(ldg_audio_play_t *play, double *out)
{
    if (LDG_UNLIKELY(!play || !out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = play->vol;

    return LDG_ERR_AOK;
}

uint32_t ldg_audio_play_status_get(ldg_audio_play_t *play, ldg_audio_play_status_t *out)
{
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!play || !out)) { return LDG_ERR_FUNC_ARG_NULL; }

    ret = ldg_mem_secure_zero(out, sizeof(ldg_audio_play_status_t));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(play->is_init != LDG_TRUTH_TRUE)) { return LDG_ERR_NOT_INIT; }

    ret = ldg_mut_lock(&play->mut);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    out->state = play->state;
    out->track_idx = play->track_idx;
    out->track_cunt = play->track_cunt;
    out->frame_pos = play->frame_pos;

    if (play->curr != 0x0)
    {
        out->frame_cunt = play->curr->frame_cunt;
        out->rate = play->curr->rate;
        out->channel_cunt = play->curr->channel_cunt;
        out->bit_depth = play->curr->bit_depth;
        ret = ldg_str_rbrcpy(out->path, play->curr->path, LDG_AUDIO_PLAY_PATH_MAX);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
        {
            ldg_mut_unlock(&play->mut);
            return ret;
        }
    }

    return ldg_mut_unlock(&play->mut);
}

uint32_t ldg_audio_play_close(ldg_audio_play_t *play, ldg_audio_dev_t *dev)
{
    uint32_t ret = 0;

    ret = play_dev_ck(play, dev);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = play_sink_release(play);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = ldg_mut_lock(&play->mut);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (play->file != 0x0)
    {
        ldg_io_file_close(play->file);
        play->file = 0x0;
    }

    play->curr = 0x0;
    play->track_cunt = LDG_AUDIO_PLAY_NONE;
    play->track_idx = LDG_AUDIO_PLAY_NONE;
    play->frame_pos = LDG_AUDIO_PLAY_NONE;
    play->state = LDG_AUDIO_PLAY_STATE_IDLE;
    play->frame_size = LDG_AUDIO_PLAY_NONE;

    return ldg_mut_unlock(&play->mut);
}
