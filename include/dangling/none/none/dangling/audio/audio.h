#ifndef LDG_AUDIO_AUDIO_H
#define LDG_AUDIO_AUDIO_H

#include <stdint.h>
#include <dangling/core/macros.h>
#include <dangling/core/types.h>

#define LDG_AUDIO_NAME_MAX 128
#define LDG_AUDIO_DESC_MAX 256
#define LDG_AUDIO_WAV_HDR_SIZE 44
#define LDG_AUDIO_DEV_ID_DEFAULT 0
#define LDG_AUDIO_DEV_STATE_CUNT 32

typedef struct ldg_audio_wav_info
{
    uint64_t data_off;
    uint64_t data_size;
    uint64_t frame_cunt;
    uint32_t rate;
    uint16_t channel_cunt;
    uint16_t bit_depth;
} ldg_audio_wav_info_t;

typedef struct ldg_audio_stream
{
    double vol;
    uint32_t id;
    uint32_t sink_id;
    char name[LDG_AUDIO_NAME_MAX];
    char app_name[LDG_AUDIO_NAME_MAX];
    uint8_t muted;
    uint8_t pudding[7];
} ldg_audio_stream_t;

typedef struct ldg_audio_sink
{
    double vol;
    uint32_t id;
    char name[LDG_AUDIO_NAME_MAX];
    char desc[LDG_AUDIO_DESC_MAX];
    uint8_t muted;
    uint8_t is_default;
    uint8_t pudding[2];
} ldg_audio_sink_t;

typedef struct ldg_audio_src
{
    double vol;
    uint32_t id;
    char name[LDG_AUDIO_NAME_MAX];
    char desc[LDG_AUDIO_DESC_MAX];
    uint8_t muted;
    uint8_t is_default;
    uint8_t pudding[2];
} ldg_audio_src_t;

typedef struct ldg_audio_dev_info
{
    char name[LDG_AUDIO_NAME_MAX];
    char desc[LDG_AUDIO_DESC_MAX];
    uint32_t id;
    uint8_t is_default;
    uint8_t pudding[3];
} ldg_audio_dev_info_t;

typedef struct ldg_audio_dev
{
    uint64_t state[LDG_AUDIO_DEV_STATE_CUNT];
    uint32_t id;
    uint32_t self_stream_id;
    uint8_t open;
    uint8_t pudding[7];
} ldg_audio_dev_t;

#define LDG_AUDIO_PLAY_PATH_MAX 512
#define LDG_AUDIO_PLAY_TRACK_MAX 64

typedef enum ldg_audio_play_state
{
    LDG_AUDIO_PLAY_STATE_IDLE = 0,
    LDG_AUDIO_PLAY_STATE_PLAYING,
    LDG_AUDIO_PLAY_STATE_PAUSED
} ldg_audio_play_state_t;

typedef struct ldg_audio_play_status
{
    char path[LDG_AUDIO_PLAY_PATH_MAX];
    uint64_t frame_pos;
    uint64_t frame_cunt;
    uint32_t rate;
    uint32_t track_idx;
    uint32_t track_cunt;
    uint16_t channel_cunt;
    uint16_t bit_depth;
    ldg_audio_play_state_t state;
    uint8_t pudding[4];
} ldg_audio_play_status_t;

typedef struct ldg_audio_play ldg_audio_play_t;

typedef uint32_t (*ldg_audio_pcm_pull_cb_t)(void *user, void *buff, uint32_t frame_cunt, uint32_t *out_cunt);

LDG_EXPORT uint32_t ldg_audio_init(void);
LDG_EXPORT void ldg_audio_shutdown(void);
LDG_EXPORT uint32_t ldg_audio_sync(void);

LDG_EXPORT uint32_t ldg_audio_dev_list(ldg_audio_dev_info_t *out, uint32_t cap, uint32_t *out_cunt);
LDG_EXPORT uint32_t ldg_audio_dev_open(uint32_t id, ldg_audio_dev_t *out);
LDG_EXPORT uint32_t ldg_audio_dev_close(ldg_audio_dev_t *dev);

LDG_EXPORT uint32_t ldg_audio_sink_pcm_open(ldg_audio_dev_t *dev, uint32_t rate, uint16_t channel_cunt, uint16_t bit_depth);
LDG_EXPORT uint32_t ldg_audio_sink_pcm_close(ldg_audio_dev_t *dev);
LDG_EXPORT uint32_t ldg_audio_sink_pcm_pause_set(ldg_audio_dev_t *dev, uint8_t paused);
LDG_EXPORT uint32_t ldg_audio_sink_pcm_vol_set(ldg_audio_dev_t *dev, double vol);
LDG_EXPORT uint32_t ldg_audio_sink_pcm_src_set(ldg_audio_dev_t *dev, ldg_audio_pcm_pull_cb_t cb, void *user);

LDG_EXPORT uint32_t ldg_audio_wav_wrap(const ldg_byte_t *pcm, uint64_t pcm_size, uint32_t rate, uint16_t channel_cunt, uint16_t bit_depth, ldg_byte_t *out, uint64_t out_cap, uint64_t *out_size);
LDG_EXPORT uint32_t ldg_audio_wav_unwrap(const ldg_byte_t *raw, uint64_t size, ldg_audio_wav_info_t *out);

LDG_EXPORT uint32_t ldg_audio_play_create(ldg_audio_play_t **out);
LDG_EXPORT uint32_t ldg_audio_play_destroy(ldg_audio_play_t *play);
LDG_EXPORT uint32_t ldg_audio_play_open(ldg_audio_play_t *play, const char *path);
LDG_EXPORT uint32_t ldg_audio_play_mem_open(ldg_audio_play_t *play, const ldg_byte_t *raw, uint64_t size);
LDG_EXPORT uint32_t ldg_audio_play_list_open(ldg_audio_play_t *play, const char *const *path, uint32_t cunt);
LDG_EXPORT uint32_t ldg_audio_play_close(ldg_audio_play_t *play, ldg_audio_dev_t *dev);
LDG_EXPORT uint32_t ldg_audio_play_start(ldg_audio_play_t *play, ldg_audio_dev_t *dev);
LDG_EXPORT uint32_t ldg_audio_play_pause(ldg_audio_play_t *play, ldg_audio_dev_t *dev);
LDG_EXPORT uint32_t ldg_audio_play_stop(ldg_audio_play_t *play, ldg_audio_dev_t *dev);
LDG_EXPORT uint32_t ldg_audio_play_next(ldg_audio_play_t *play, ldg_audio_dev_t *dev);
LDG_EXPORT uint32_t ldg_audio_play_prev(ldg_audio_play_t *play, ldg_audio_dev_t *dev);
LDG_EXPORT uint32_t ldg_audio_play_track_set(ldg_audio_play_t *play, ldg_audio_dev_t *dev, uint32_t track_idx);
LDG_EXPORT uint32_t ldg_audio_play_loop_set(ldg_audio_play_t *play, uint8_t loop);
LDG_EXPORT uint32_t ldg_audio_play_vol_set(ldg_audio_play_t *play, ldg_audio_dev_t *dev, double vol);
LDG_EXPORT uint32_t ldg_audio_play_vol_get(ldg_audio_play_t *play, double *out);
LDG_EXPORT uint32_t ldg_audio_play_status_get(ldg_audio_play_t *play, ldg_audio_play_status_t *out);
LDG_EXPORT uint32_t ldg_audio_play_fmt_get(ldg_audio_play_t *play, uint32_t *out_rate, uint16_t *out_channel_cunt, uint16_t *out_bit_depth);
LDG_EXPORT uint32_t ldg_audio_play_frames_pull(ldg_audio_play_t *play, void *buff, uint64_t buff_size, uint32_t expect_frame_size, uint32_t *out_cunt);

LDG_EXPORT uint32_t ldg_audio_master_vol_get(ldg_audio_dev_t *dev, double *vol);
LDG_EXPORT uint32_t ldg_audio_master_vol_set(ldg_audio_dev_t *dev, double vol);
LDG_EXPORT uint32_t ldg_audio_stream_vol_get(ldg_audio_dev_t *dev, uint32_t stream_id, double *vol);
LDG_EXPORT uint32_t ldg_audio_stream_vol_set(ldg_audio_dev_t *dev, uint32_t stream_id, double vol);
LDG_EXPORT uint32_t ldg_audio_stream_mute_get(ldg_audio_dev_t *dev, uint32_t stream_id, uint8_t *muted);
LDG_EXPORT uint32_t ldg_audio_stream_mute_set(ldg_audio_dev_t *dev, uint32_t stream_id, uint8_t muted);

LDG_EXPORT uint32_t ldg_audio_stream_list(ldg_audio_dev_t *dev, ldg_audio_stream_t **streams, uint32_t *cunt);
LDG_EXPORT void ldg_audio_stream_free(ldg_audio_stream_t *streams);
LDG_EXPORT uint32_t ldg_audio_stream_name_get(ldg_audio_dev_t *dev, const char *name, ldg_audio_stream_t *stream);

LDG_EXPORT void ldg_audio_self_reg(ldg_audio_dev_t *dev, uint32_t stream_id);
LDG_EXPORT uint64_t ldg_audio_self_id_get(ldg_audio_dev_t *dev);
LDG_EXPORT uint32_t ldg_audio_stream_self_get(ldg_audio_dev_t *dev, ldg_audio_stream_t *stream);
LDG_EXPORT uint32_t ldg_audio_self_vol_get(ldg_audio_dev_t *dev, double *vol);
LDG_EXPORT uint32_t ldg_audio_self_vol_set(ldg_audio_dev_t *dev, double vol);

LDG_EXPORT uint32_t ldg_audio_sink_list(ldg_audio_sink_t **sinks, uint32_t *cunt);
LDG_EXPORT void ldg_audio_sink_free(ldg_audio_sink_t *sinks);
LDG_EXPORT uint32_t ldg_audio_src_list(ldg_audio_src_t **srcs, uint32_t *cunt);
LDG_EXPORT void ldg_audio_src_free(ldg_audio_src_t *srcs);
LDG_EXPORT uint32_t ldg_audio_default_sink_get(ldg_audio_sink_t *sink);
LDG_EXPORT uint32_t ldg_audio_default_src_get(ldg_audio_src_t *src);

LDG_EXPORT uint32_t ldg_audio_duck(ldg_audio_dev_t *dev, double factor, uint32_t exclude_stream_id);
LDG_EXPORT uint32_t ldg_audio_unduck(ldg_audio_dev_t *dev);

#endif
