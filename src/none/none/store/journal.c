#include <stddef.h>
#include <stdint.h>
#include <dangling/core/bits.h>
#include <dangling/core/err.h>
#include <dangling/io/path.h>
#include <dangling/mem/cpy.h>
#include <dangling/mem/mem.h>
#include <dangling/store/journal.h>
#include "disk.h"

#define JOURNAL_FMT_REV 1U
#define JOURNAL_SCHEMA_DEFAULT 1U
#define JOURNAL_BLK_SIZE (64 * LDG_KIB)
#define JOURNAL_BUFF_SIZE (64 * LDG_KIB)
#define JOURNAL_DESC_TAG 0x444a444cU
#define JOURNAL_SEG_TAG 0x534a444cU
#define JOURNAL_GROUP_TAG 0x474a444cU
#define JOURNAL_FOOTER_TAG 0x464a444cU
#define JOURNAL_IDX_TAG 0x494a444cU
#define JOURNAL_NAME_DIGITS 16U
#define JOURNAL_AGGREGATE_NONE_LEN 0U
#define JOURNAL_POS_MAX ((uint64_t)INT64_MAX - JOURNAL_BLK_SIZE)

typedef struct journal_desc
{
    uint8_t tag[4];
    uint8_t fmt[4];
    uint8_t schema[4];
    uint8_t rec_max[4];
    uint8_t seg_span[8];
    uint8_t rollup_size[4];
    uint8_t rollup_crc[4];
    uint8_t generation[8];
    uint8_t seg[8];
    uint8_t end[8];
    uint8_t stamp[8];
    uint8_t first[8];
    uint8_t total[8];
    uint8_t reclaimed[8];
    uint8_t crc[4];
} journal_desc_t;

typedef struct journal_mark
{
    uint8_t tag[4];
    uint8_t seg[8];
    uint8_t end[8];
    uint8_t crc[4];
} journal_mark_t;

typedef struct journal_frame
{
    uint8_t len[4];
    uint8_t kind[4];
    uint8_t stamp[8];
    uint8_t crc[4];
} journal_frame_t;

typedef struct journal_state
{
    uint64_t generation;
    uint64_t seg;
    uint64_t end;
    uint64_t stamp;
    uint64_t first;
    uint64_t total;
    uint64_t reclaimed;
} journal_state_t;

struct ldg_store_journal
{
    journal_state_t saved;
    journal_state_t work;
    ldg_store_journal_conf_t conf;
    ldg_io_file_t lock;
    ldg_io_file_t idx;
    ldg_io_file_t active;
    ldg_io_file_t reader;
    uint64_t reader_seg;
    uint64_t reader_pos;
    uint64_t reader_len;
    uint64_t group;
    uint64_t buff_len;
    uint8_t *rollup;
    uint8_t *candidate;
    uint8_t *frame;
    char dir[LDG_IO_PATH_MAX];
    char path[LDG_IO_PATH_MAX];
    char desc[LDG_IO_PATH_MAX];
    char temp[LDG_IO_PATH_MAX];
    uint8_t buff[JOURNAL_BUFF_SIZE];
    uint8_t reader_buff[JOURNAL_BUFF_SIZE];
    uint8_t uncertain;
    uint8_t dirty;
    uint8_t crc_hw;
    uint8_t pudding[5];
};

static uint64_t journal_le_get(const uint8_t *src, uint32_t len)
{
    uint64_t val = 0;
    while (len) { val = (val << LDG_BYTE_BITS) | src[--len]; }
    return val;
}

static void journal_le_set(uint8_t *dst, uint32_t len, uint64_t val)
{
    uint32_t idx = 0;
    for (idx = 0; idx < len; ++idx)
    {
        dst[idx] = (uint8_t)val;
        val >>= LDG_BYTE_BITS;
    }
}

#define JOURNAL_GET(field) journal_le_get((field), sizeof(field))
#define JOURNAL_SET(field, val) journal_le_set((field), sizeof(field), (val))

static uint64_t journal_blk_next(uint64_t end)
{
    return (end + JOURNAL_BLK_SIZE - 1) & ~(JOURNAL_BLK_SIZE - 1);
}

static uint32_t journal_path_get(ldg_store_journal_t *journal, uint64_t seg)
{
    char name[] = "seg-0000000000000000";
    const char digit[] = "0123456789abcdef";
    uint32_t idx = 0;

    for (idx = 0; idx < JOURNAL_NAME_DIGITS; ++idx)
    {
        name[sizeof(name) - LDG_STR_TERM_SIZE - 1 - idx] = digit[seg & LDG_NIBBLE_MASK];
        seg >>= LDG_NIBBLE_BITS;
    }
    return ldg_io_path_join(journal->dir, name, journal->path, sizeof(journal->path));
}

static uint32_t journal_rd_at(ldg_io_file_t *file, uint64_t pos, void *dst, uint64_t len)
{
    uint32_t res = ldg_io_file_seek(file, pos, LDG_IO_SEEK_START);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    return ldg_store_disk_rd(file, dst, len);
}

static uint32_t journal_wr_at(ldg_io_file_t *file, uint64_t pos, const void *src, uint64_t len)
{
    uint32_t res = ldg_io_file_seek(file, pos, LDG_IO_SEEK_START);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    return ldg_store_disk_wr(file, src, len);
}

static uint32_t journal_closed(ldg_io_file_t *file, uint32_t ret)
{
    uint32_t res = ldg_store_disk_close(file);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    return ret;
}

static uint32_t journal_mark_set(ldg_store_journal_t *journal, journal_mark_t *mark, uint32_t tag, uint64_t seg, uint64_t end, const void *aggregate, uint32_t len)
{
    uint32_t crc = 0;
    uint32_t res = 0;
    JOURNAL_SET(mark->tag, tag);
    JOURNAL_SET(mark->seg, seg);
    JOURNAL_SET(mark->end, end);
    res = ldg_store_disk_crc_get(journal->crc_hw, LDG_STORE_DISK_CRC_SEED, mark, offsetof(journal_mark_t, crc), &crc);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_store_disk_crc_get(journal->crc_hw, crc, aggregate, len, &crc);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    JOURNAL_SET(mark->crc, crc);
    return LDG_ERR_AOK;
}

static uint32_t journal_mark_ck(ldg_store_journal_t *journal, const journal_mark_t *mark, uint32_t tag, const void *aggregate, uint32_t len)
{
    uint32_t crc = 0;
    uint32_t res = ldg_store_disk_crc_get(journal->crc_hw, LDG_STORE_DISK_CRC_SEED, mark, offsetof(journal_mark_t, crc), &crc);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_store_disk_crc_get(journal->crc_hw, crc, aggregate, len, &crc);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(JOURNAL_GET(mark->tag) != tag || JOURNAL_GET(mark->crc) != crc)) { return LDG_ERR_IO_FMT; }

    return LDG_ERR_AOK;
}

static uint32_t journal_idx_get(ldg_store_journal_t *journal, uint64_t idx, uint64_t *seg, uint64_t *end)
{
    journal_mark_t mark = LDG_STRUCT_ZERO_INIT;
    uint32_t res = journal_rd_at(&journal->idx, idx * JOURNAL_BLK_SIZE, &mark, sizeof(mark));
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = journal_mark_ck(journal, &mark, JOURNAL_IDX_TAG, 0x0, JOURNAL_AGGREGATE_NONE_LEN);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    *seg = JOURNAL_GET(mark.seg);
    *end = JOURNAL_GET(mark.end);
    if (LDG_UNLIKELY(*seg >= journal->saved.seg || *end < sizeof(mark) * 2 + sizeof(journal_frame_t) || *end > JOURNAL_POS_MAX)) { return LDG_ERR_IO_FMT; }

    return LDG_ERR_AOK;
}

static uint32_t journal_lower_bound(ldg_store_journal_t *journal, uint64_t seg, uint64_t *out)
{
    uint64_t low = journal->saved.first;
    uint64_t high = journal->saved.total;
    uint64_t mid = 0;
    uint64_t found = 0;
    uint64_t end = 0;
    uint32_t res = 0;

    while (low < high)
    {
        mid = low + (high - low) / 2;
        res = journal_idx_get(journal, mid, &found, &end);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        if (found < seg) { low = mid + 1; }
        else { high = mid; }
    }
    *out = low;
    return LDG_ERR_AOK;
}

static uint32_t journal_desc_wr(ldg_store_journal_t *journal)
{
    journal_desc_t desc = LDG_STRUCT_ZERO_INIT;
    ldg_io_file_t file = { .handle = LDG_IO_FILE_HANDLE_NONE };
    uint32_t crc = 0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(journal->saved.generation == UINT64_MAX)) { return LDG_ERR_FULL; }

    res = ldg_store_disk_crc_get(journal->crc_hw, LDG_STORE_DISK_CRC_SEED, journal->rollup, journal->conf.rollup_size, &crc);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    JOURNAL_SET(desc.tag, JOURNAL_DESC_TAG);
    JOURNAL_SET(desc.fmt, JOURNAL_FMT_REV);
    JOURNAL_SET(desc.schema, journal->conf.schema_rev);
    JOURNAL_SET(desc.rec_max, journal->conf.rec_max);
    JOURNAL_SET(desc.seg_span, journal->conf.seg_span);
    JOURNAL_SET(desc.rollup_size, journal->conf.rollup_size);
    JOURNAL_SET(desc.rollup_crc, crc);
    JOURNAL_SET(desc.generation, journal->saved.generation + 1);
    JOURNAL_SET(desc.seg, journal->work.seg);
    JOURNAL_SET(desc.end, journal->work.end);
    JOURNAL_SET(desc.stamp, journal->work.stamp);
    JOURNAL_SET(desc.first, journal->work.first);
    JOURNAL_SET(desc.total, journal->work.total);
    JOURNAL_SET(desc.reclaimed, journal->work.reclaimed);
    res = ldg_store_disk_crc_get(journal->crc_hw, LDG_STORE_DISK_CRC_SEED, &desc, offsetof(journal_desc_t, crc), &crc);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    JOURNAL_SET(desc.crc, crc);
    res = ldg_store_disk_open(journal->temp, LDG_IO_WR_ONLY | LDG_IO_CREATE | LDG_IO_TRUNCATE, &file);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_store_disk_wr(&file, &desc, sizeof(desc));
    if (res == LDG_ERR_AOK && journal->conf.rollup_size) { res = ldg_store_disk_wr(&file, journal->rollup, journal->conf.rollup_size); }

    if (res == LDG_ERR_AOK) { res = ldg_io_file_commit(&file); }

    res = journal_closed(&file, res);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_store_disk_publish(journal->temp, journal->desc, journal->dir, &journal->uncertain);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    journal->work.generation++;
    journal->saved = journal->work;
    return LDG_ERR_AOK;
}

static uint32_t journal_desc_rd(ldg_store_journal_t *journal, ldg_io_file_t *file)
{
    journal_desc_t desc = LDG_STRUCT_ZERO_INIT;
    ldg_io_info_t info = LDG_STRUCT_ZERO_INIT;
    journal_state_t *state = &journal->work;
    uint32_t crc = 0;
    uint32_t res = ldg_store_disk_rd(file, &desc, sizeof(desc));

    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_store_disk_crc_get(journal->crc_hw, LDG_STORE_DISK_CRC_SEED, &desc, offsetof(journal_desc_t, crc), &crc);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(JOURNAL_GET(desc.tag) != JOURNAL_DESC_TAG || JOURNAL_GET(desc.crc) != crc)) { return LDG_ERR_IO_FMT; }

    if (LDG_UNLIKELY(JOURNAL_GET(desc.fmt) != JOURNAL_FMT_REV)) { return LDG_ERR_UNSUPPORTED; }

    if (LDG_UNLIKELY(JOURNAL_GET(desc.schema) != journal->conf.schema_rev || JOURNAL_GET(desc.rec_max) != journal->conf.rec_max || JOURNAL_GET(desc.seg_span) != journal->conf.seg_span || JOURNAL_GET(desc.rollup_size) != journal->conf.rollup_size)) { return LDG_ERR_INVALID; }

    res = ldg_io_file_info_get(file, &info);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(info.size != sizeof(desc) + (uint64_t)journal->conf.rollup_size)) { return LDG_ERR_IO_FMT; }

    if (journal->conf.rollup_size)
    {
        res = ldg_store_disk_rd(file, journal->rollup, journal->conf.rollup_size);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
    }

    res = ldg_store_disk_crc_get(journal->crc_hw, LDG_STORE_DISK_CRC_SEED, journal->rollup, journal->conf.rollup_size, &crc);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(JOURNAL_GET(desc.rollup_crc) != crc)) { return LDG_ERR_IO_FMT; }

    state->generation = JOURNAL_GET(desc.generation);
    state->seg = JOURNAL_GET(desc.seg);
    state->end = JOURNAL_GET(desc.end);
    state->stamp = JOURNAL_GET(desc.stamp);
    state->first = JOURNAL_GET(desc.first);
    state->total = JOURNAL_GET(desc.total);
    state->reclaimed = JOURNAL_GET(desc.reclaimed);
    if (LDG_UNLIKELY(!state->generation || state->reclaimed > state->first || state->first > state->total || state->total > JOURNAL_POS_MAX / JOURNAL_BLK_SIZE)) { return LDG_ERR_IO_FMT; }

    if (state->seg == UINT64_MAX) { if (LDG_UNLIKELY(state->end || state->total || state->stamp)) { return LDG_ERR_IO_FMT; } }
    else if (LDG_UNLIKELY(state->end < sizeof(journal_mark_t) * 2 + sizeof(journal_frame_t) || state->end > JOURNAL_POS_MAX || state->stamp == UINT64_MAX || state->stamp / journal->conf.seg_span != state->seg)) { return LDG_ERR_IO_FMT; }

    journal->saved = *state;
    return LDG_ERR_AOK;
}

static uint32_t journal_seg_open(ldg_store_journal_t *journal, uint64_t seg, uint64_t end, uint32_t flags, ldg_io_file_t *file)
{
    journal_mark_t mark = LDG_STRUCT_ZERO_INIT;
    ldg_io_info_t info = LDG_STRUCT_ZERO_INIT;
    uint32_t res = journal_path_get(journal, seg);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_store_disk_open(journal->path, flags, file);
    if (res == LDG_ERR_IO_NOT_FOUND) { return LDG_ERR_IO_FMT; }

    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_store_disk_rd(file, &mark, sizeof(mark));
    if (res == LDG_ERR_AOK) { res = journal_mark_ck(journal, &mark, JOURNAL_SEG_TAG, 0x0, JOURNAL_AGGREGATE_NONE_LEN); }

    if (res == LDG_ERR_AOK && (JOURNAL_GET(mark.seg) != seg || JOURNAL_GET(mark.end) != sizeof(mark))) { res = LDG_ERR_IO_FMT; }

    if (res == LDG_ERR_AOK) { res = ldg_io_file_info_get(file, &info); }

    if (res == LDG_ERR_AOK && info.size < end) { res = LDG_ERR_IO_FMT; }

    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return journal_closed(file, res); }

    return LDG_ERR_AOK;
}

static uint32_t journal_lock_mark(ldg_store_journal_t *journal)
{
    uint8_t mark = JOURNAL_FMT_REV;
    uint32_t res = journal_wr_at(&journal->lock, 0, &mark, sizeof(mark));
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    return ldg_io_file_commit(&journal->lock);
}

static uint32_t journal_open(ldg_store_journal_t *journal, const char *dir)
{
    ldg_io_file_t file = { .handle = LDG_IO_FILE_HANDLE_NONE };
    ldg_io_info_t info = LDG_STRUCT_ZERO_INIT;
    uint32_t res = 0;
    uint8_t fresh = 0;
    uint8_t established = 0;

    res = ldg_store_disk_path_get(dir, journal->dir);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = journal_path_get(journal, 0);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_store_disk_dir_create(journal->dir, journal->path);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_store_disk_blk_ck(journal->dir, JOURNAL_BLK_SIZE, journal->path);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_io_path_join(journal->dir, "journal.lock", journal->path, sizeof(journal->path));
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_store_disk_lock(journal->path, journal->dir, &journal->lock);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_io_file_info_get(&journal->lock, &info);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    established = info.size != 0;
    res = ldg_io_path_join(journal->dir, "journal", journal->desc, sizeof(journal->desc));
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_io_path_join(journal->dir, "journal.new", journal->temp, sizeof(journal->temp));
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_store_disk_open(journal->desc, LDG_IO_RD_ONLY, &file);
    if (res == LDG_ERR_IO_NOT_FOUND)
    {
        if (LDG_UNLIKELY(established)) { return LDG_ERR_IO_FMT; }

        fresh = LDG_TRUTH_TRUE;
    }
    else
    {
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        res = journal_desc_rd(journal, &file);
        res = journal_closed(&file, res);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
    }

    res = ldg_io_path_join(journal->dir, "journal.index", journal->path, sizeof(journal->path));
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (fresh)
    {
        res = ldg_store_disk_open(journal->path, LDG_IO_RD_WR | LDG_IO_CREATE | LDG_STORE_DISK_SPARSE, &journal->idx);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        res = ldg_io_file_info_get(&journal->idx, &info);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        if (LDG_UNLIKELY(info.size != 0)) { return LDG_ERR_IO_FMT; }

        res = ldg_io_file_commit(&journal->idx);
        if (res == LDG_ERR_AOK) { res = ldg_store_disk_dir_sync(journal->dir); }

        if (res == LDG_ERR_AOK) { res = journal_desc_wr(journal); }

        if (res == LDG_ERR_AOK) { res = journal_lock_mark(journal); }

        return res;
    }

    res = ldg_store_disk_open(journal->path, LDG_IO_RD_WR | LDG_STORE_DISK_SPARSE, &journal->idx);
    if (res == LDG_ERR_IO_NOT_FOUND) { return LDG_ERR_IO_FMT; }

    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_io_file_info_get(&journal->idx, &info);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(journal->saved.total && info.size < (journal->saved.total - 1) * JOURNAL_BLK_SIZE + sizeof(journal_mark_t))) { return LDG_ERR_IO_FMT; }

    if (journal->saved.seg != UINT64_MAX)
    {
        res = journal_seg_open(journal, journal->saved.seg, journal->saved.end, LDG_IO_RD_WR, &journal->active);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
    }

    if (!established) { return journal_lock_mark(journal); }

    return LDG_ERR_AOK;
}

uint32_t ldg_store_journal_conf_default_get(ldg_store_journal_conf_t *out)
{
    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = (ldg_store_journal_conf_t) { .schema_rev = JOURNAL_SCHEMA_DEFAULT };
    return LDG_ERR_AOK;
}

uint32_t ldg_store_journal_pool_size_get(const ldg_store_journal_conf_t *conf, uint64_t *out)
{
    uint64_t aggregate = 0;
    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0;
    if (LDG_UNLIKELY(!conf || !conf->dir)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!conf->dir[0] || !conf->rec_max || !conf->seg_span || (conf->rollup_size && !conf->rollup_cb))) { return LDG_ERR_FUNC_ARG_INVALID; }

    aggregate = ((uint64_t)conf->rollup_size + LDG_MEM_POOL_VAR_ALIGN - 1) & ~(uint64_t)(LDG_MEM_POOL_VAR_ALIGN - 1);
    *out = sizeof(ldg_store_journal_t) + aggregate * 2 + sizeof(journal_frame_t) + (uint64_t)conf->rec_max;
    return LDG_ERR_AOK;
}

uint32_t ldg_store_journal_uncreate(ldg_store_journal_t **journal)
{
    ldg_store_journal_t *ctx = 0x0;
    uint32_t res = 0;
    if (LDG_UNLIKELY(!journal || !*journal)) { return LDG_ERR_FUNC_ARG_NULL; }

    ctx = *journal;
    *journal = 0x0;
    res = ldg_store_disk_close(&ctx->reader);
    res = journal_closed(&ctx->active, res);
    res = journal_closed(&ctx->idx, res);
    return journal_closed(&ctx->lock, res);
}

uint32_t ldg_store_journal_create(ldg_mem_pool_t *pool, const ldg_store_journal_conf_t *conf, ldg_store_journal_t **out)
{
    ldg_store_journal_t *ctx = 0x0;
    uint64_t size = 0;
    uint64_t aggregate = 0;
    uint32_t res = 0;
    uint32_t ret = 0;
    uint8_t crc_hw = 0;
    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0x0;
    if (LDG_UNLIKELY(!pool)) { return LDG_ERR_FUNC_ARG_NULL; }

    res = ldg_store_journal_pool_size_get(conf, &size);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    crc_hw = ldg_store_disk_crc_hw_is();
    if (LDG_UNLIKELY(crc_hw != LDG_TRUTH_TRUE && crc_hw != LDG_TRUTH_FALSE)) { return crc_hw; }

    if (LDG_UNLIKELY(ldg_mem_pool_var_is(pool) != LDG_TRUTH_TRUE)) { return LDG_ERR_MEM_POOL_INVALID; }

    res = ldg_mem_pool_alloc(pool, size, (void **)&ctx);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    ctx->conf = *conf;
    ctx->conf.dir = ctx->dir;
    ctx->idx.handle = LDG_IO_FILE_HANDLE_NONE;
    ctx->lock.handle = LDG_IO_FILE_HANDLE_NONE;
    ctx->reader.handle = LDG_IO_FILE_HANDLE_NONE;
    ctx->active.handle = LDG_IO_FILE_HANDLE_NONE;
    ctx->reader_seg = UINT64_MAX;
    ctx->saved.seg = UINT64_MAX;
    ctx->work.seg = UINT64_MAX;
    ctx->crc_hw = crc_hw;
    aggregate = ((uint64_t)conf->rollup_size + LDG_MEM_POOL_VAR_ALIGN - 1) & ~(uint64_t)(LDG_MEM_POOL_VAR_ALIGN - 1);
    ctx->rollup = (uint8_t *)(ctx + 1);
    ctx->candidate = ctx->rollup + aggregate;
    ctx->frame = ctx->candidate + aggregate;
    ret = journal_open(ctx, conf->dir);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
    {
        res = ldg_store_journal_uncreate(&ctx);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        return ret;
    }

    *out = ctx;
    return LDG_ERR_AOK;
}

static uint32_t journal_buff_flush(ldg_store_journal_t *journal)
{
    uint32_t res = 0;
    if (!journal->buff_len) { return LDG_ERR_AOK; }

    res = journal_wr_at(&journal->active, journal->work.end - journal->buff_len, journal->buff, journal->buff_len);
    if (res == LDG_ERR_AOK) { journal->buff_len = 0; }

    return res;
}

static uint32_t journal_group_finish(ldg_store_journal_t *journal)
{
    journal_mark_t mark = LDG_STRUCT_ZERO_INIT;
    uint32_t res = 0;
    if (!journal->group) { return LDG_ERR_AOK; }

    res = journal_buff_flush(journal);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = journal_mark_set(journal, &mark, JOURNAL_GROUP_TAG, journal->work.seg, journal->work.end, 0x0, JOURNAL_AGGREGATE_NONE_LEN);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    return journal_wr_at(&journal->active, journal->group, &mark, sizeof(mark));
}

static uint32_t journal_seg_seal(ldg_store_journal_t *journal)
{
    journal_mark_t mark = LDG_STRUCT_ZERO_INIT;
    uint64_t footer = journal_blk_next(journal->work.end);
    uint32_t res = 0;
    if (LDG_UNLIKELY(journal->work.total >= JOURNAL_POS_MAX / JOURNAL_BLK_SIZE || footer > (uint64_t)INT64_MAX - sizeof(mark) - journal->conf.rollup_size)) { return LDG_ERR_FULL; }

    res = journal_group_finish(journal);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = journal_mark_set(journal, &mark, JOURNAL_FOOTER_TAG, journal->work.seg, journal->work.end, journal->rollup, journal->conf.rollup_size);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = journal_wr_at(&journal->active, footer, &mark, sizeof(mark));
    if (res == LDG_ERR_AOK && journal->conf.rollup_size) { res = ldg_store_disk_wr(&journal->active, journal->rollup, journal->conf.rollup_size); }

    if (res == LDG_ERR_AOK) { res = ldg_io_file_commit(&journal->active); }

    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = journal_mark_set(journal, &mark, JOURNAL_IDX_TAG, journal->work.seg, journal->work.end, 0x0, JOURNAL_AGGREGATE_NONE_LEN);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    return journal_wr_at(&journal->idx, journal->work.total * JOURNAL_BLK_SIZE, &mark, sizeof(mark));
}

static uint32_t journal_seg_start(ldg_store_journal_t *journal, uint64_t seg, uint64_t size)
{
    journal_mark_t mark = LDG_STRUCT_ZERO_INIT;
    ldg_io_file_t file = { .handle = LDG_IO_FILE_HANDLE_NONE };
    uint32_t res = journal_path_get(journal, seg);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_store_disk_open(journal->path, LDG_IO_RD_WR | LDG_IO_CREATE | LDG_IO_TRUNCATE | LDG_STORE_DISK_SPARSE, &file);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = journal_mark_set(journal, &mark, JOURNAL_SEG_TAG, seg, sizeof(mark), 0x0, JOURNAL_AGGREGATE_NONE_LEN);
    if (res == LDG_ERR_AOK) { res = ldg_store_disk_wr(&file, &mark, sizeof(mark)); }

    if (res == LDG_ERR_AOK && size > JOURNAL_BUFF_SIZE) { res = journal_wr_at(&file, sizeof(mark) * 2, journal->frame, size); }

    if (res == LDG_ERR_AOK && journal->work.seg != UINT64_MAX) { res = journal_seg_seal(journal); }

    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return journal_closed(&file, res); }

    res = ldg_store_disk_close(&journal->active);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK))
    {
        journal->uncertain = LDG_TRUTH_TRUE;
        return journal_closed(&file, res);
    }

    journal->active = file;
    if (journal->work.seg != UINT64_MAX) { ++journal->work.total; }

    journal->work.seg = seg;
    journal->group = sizeof(mark);
    journal->work.end = sizeof(mark) * 2 + size;
    if (size <= JOURNAL_BUFF_SIZE)
    {
        res = ldg_mem_cpy(journal->buff, journal->frame, size);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        journal->buff_len = size;
    }

    return LDG_ERR_AOK;
}

static uint32_t journal_seg_append(ldg_store_journal_t *journal, uint64_t size)
{
    uint64_t group = journal->group;
    uint64_t pos = journal->work.end;
    uint32_t res = 0;
    if (!group)
    {
        group = journal_blk_next(pos);
        pos = group + sizeof(journal_mark_t);
    }

    if (LDG_UNLIKELY(pos > JOURNAL_POS_MAX || size > JOURNAL_POS_MAX - pos)) { return LDG_ERR_FULL; }

    if (size > JOURNAL_BUFF_SIZE - journal->buff_len)
    {
        res = journal_buff_flush(journal);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
    }

    if (size > JOURNAL_BUFF_SIZE)
    {
        res = journal_wr_at(&journal->active, pos, journal->frame, size);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
    }
    else
    {
        res = ldg_mem_cpy(journal->buff + journal->buff_len, journal->frame, size);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        journal->buff_len += size;
    }

    journal->group = group;
    journal->work.end = pos + size;
    return LDG_ERR_AOK;
}

uint32_t ldg_store_journal_append(ldg_store_journal_t *journal, uint32_t kind, uint64_t stamp, const void *data, uint32_t len)
{
    journal_frame_t hdr = LDG_STRUCT_ZERO_INIT;
    uint64_t seg = 0;
    uint64_t size = sizeof(hdr) + (uint64_t)len;
    uint32_t crc = 0;
    uint32_t res = 0;
    uint8_t *old = 0x0;
    if (LDG_UNLIKELY(!journal || (!data && len))) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(journal->uncertain)) { return LDG_ERR_NOT_INIT; }

    if (LDG_UNLIKELY(stamp == UINT64_MAX || stamp < journal->work.stamp || len > journal->conf.rec_max)) { return LDG_ERR_RANGE; }

    seg = stamp / journal->conf.seg_span;
    if (journal->conf.rollup_size)
    {
        if (seg == journal->work.seg) { res = ldg_mem_cpy(journal->candidate, journal->rollup, journal->conf.rollup_size); }
        else { res = ldg_mem_zero(journal->candidate, journal->conf.rollup_size); }

        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        res = journal->conf.rollup_cb(journal->conf.rollup_user, kind, stamp, data, len, journal->candidate);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
    }

    JOURNAL_SET(hdr.kind, kind);
    JOURNAL_SET(hdr.stamp, stamp);
    JOURNAL_SET(hdr.len, len);
    res = ldg_store_disk_crc_get(journal->crc_hw, LDG_STORE_DISK_CRC_SEED, &hdr, offsetof(journal_frame_t, crc), &crc);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (len)
    {
        res = ldg_store_disk_crc_get(journal->crc_hw, crc, data, len, &crc);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        res = ldg_mem_cpy(journal->frame + sizeof(hdr), data, len);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
    }

    JOURNAL_SET(hdr.crc, crc);
    res = ldg_mem_cpy(journal->frame, &hdr, sizeof(hdr));
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (seg == journal->work.seg) { res = journal_seg_append(journal, size); }
    else { res = journal_seg_start(journal, seg, size); }

    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    old = journal->rollup;
    journal->rollup = journal->candidate;
    journal->candidate = old;
    journal->work.stamp = stamp;
    journal->dirty = LDG_TRUTH_TRUE;
    return LDG_ERR_AOK;
}

uint32_t ldg_store_journal_sync(ldg_store_journal_t *journal)
{
    uint32_t res = 0;
    if (LDG_UNLIKELY(!journal)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(journal->uncertain)) { return LDG_ERR_NOT_INIT; }

    if (!journal->dirty) { return LDG_ERR_AOK; }

    res = journal_group_finish(journal);
    if (res == LDG_ERR_AOK) { res = ldg_io_file_commit(&journal->active); }

    if (res == LDG_ERR_AOK && journal->work.total != journal->saved.total) { res = ldg_io_file_commit(&journal->idx); }

    if (res == LDG_ERR_AOK && journal->work.seg != journal->saved.seg) { res = ldg_store_disk_dir_sync(journal->dir); }

    if (res == LDG_ERR_AOK) { res = journal_desc_wr(journal); }

    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    journal->dirty = LDG_TRUTH_FALSE;
    journal->group = 0;
    return LDG_ERR_AOK;
}

static uint32_t journal_reader_sel(ldg_store_journal_t *journal, uint64_t seg, uint64_t end)
{
    uint32_t res = 0;
    if (journal->reader_seg == seg) { return LDG_ERR_AOK; }

    res = ldg_store_disk_close(&journal->reader);
    journal->reader_seg = UINT64_MAX;
    journal->reader_len = 0;
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = journal_seg_open(journal, seg, end, LDG_IO_RD_ONLY, &journal->reader);
    if (res == LDG_ERR_AOK) { journal->reader_seg = seg; }

    return res;
}

static uint32_t journal_reader_rd(ldg_store_journal_t *journal, uint64_t end, uint64_t pos, void *dst, uint64_t len)
{
    uint64_t take = 0;
    uint32_t res = 0;
    if (LDG_UNLIKELY(pos > end || len > end - pos)) { return LDG_ERR_IO_FMT; }

    if (len > sizeof(journal->reader_buff)) { return journal_rd_at(&journal->reader, pos, dst, len); }

    if (pos < journal->reader_pos || pos - journal->reader_pos > journal->reader_len || len > journal->reader_len - (pos - journal->reader_pos))
    {
        take = end - pos;
        if (take > sizeof(journal->reader_buff)) { take = sizeof(journal->reader_buff); }

        journal->reader_len = 0;
        res = journal_rd_at(&journal->reader, pos, journal->reader_buff, take);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        journal->reader_pos = pos;
        journal->reader_len = take;
    }

    return ldg_mem_cpy(dst, journal->reader_buff + (pos - journal->reader_pos), len);
}

uint32_t ldg_store_journal_iter_begin(ldg_store_journal_t *journal, uint64_t low, uint64_t high, ldg_store_journal_iter_t *iter)
{
    uint32_t res = 0;
    if (LDG_UNLIKELY(!iter)) { return LDG_ERR_FUNC_ARG_NULL; }

    *iter = (ldg_store_journal_iter_t) { .seg = UINT64_MAX };
    if (LDG_UNLIKELY(!journal)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(journal->uncertain)) { return LDG_ERR_NOT_INIT; }

    if (LDG_UNLIKELY(low > high)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (low == high || journal->saved.seg == UINT64_MAX || low > journal->saved.stamp) { iter->idx = journal->saved.total + 1; }
    else
    {
        res = journal_lower_bound(journal, low / journal->conf.seg_span, &iter->idx);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
    }

    iter->journal = journal;
    iter->generation = journal->saved.generation;
    iter->low = low;
    iter->high = high;
    return LDG_ERR_AOK;
}

static uint32_t journal_iter_seg(ldg_store_journal_iter_t *iter)
{
    ldg_store_journal_t *journal = iter->journal;
    uint64_t seg = 0;
    uint64_t end = 0;
    uint32_t res = 0;
    if (iter->idx > journal->saved.total) { return LDG_ERR_EOF; }

    if (iter->idx == journal->saved.total)
    {
        seg = journal->saved.seg;
        end = journal->saved.end;
    }
    else
    {
        res = journal_idx_get(journal, iter->idx, &seg, &end);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
    }

    if (seg == UINT64_MAX || seg > (iter->high - 1) / journal->conf.seg_span) { return LDG_ERR_EOF; }

    res = journal_reader_sel(journal, seg, end);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    iter->seg = seg;
    iter->seg_end = end;
    iter->pos = sizeof(journal_mark_t);
    iter->group_end = iter->pos;
    return LDG_ERR_AOK;
}

static uint32_t journal_iter_group(ldg_store_journal_iter_t *iter)
{
    journal_mark_t mark = LDG_STRUCT_ZERO_INIT;
    uint64_t pos = iter->pos;
    uint64_t end = 0;
    uint32_t res = 0;
    if (pos != sizeof(mark)) { pos = journal_blk_next(pos); }

    res = journal_reader_rd(iter->journal, iter->seg_end, pos, &mark, sizeof(mark));
    if (res == LDG_ERR_AOK) { res = journal_mark_ck(iter->journal, &mark, JOURNAL_GROUP_TAG, 0x0, JOURNAL_AGGREGATE_NONE_LEN); }

    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    end = JOURNAL_GET(mark.end);
    if (LDG_UNLIKELY(JOURNAL_GET(mark.seg) != iter->seg || end > iter->seg_end || end < pos + sizeof(mark) + sizeof(journal_frame_t))) { return LDG_ERR_IO_FMT; }

    iter->group_end = end;
    iter->pos = pos + sizeof(mark);
    return LDG_ERR_AOK;
}

static uint32_t journal_iter_frame(ldg_store_journal_iter_t *iter, journal_frame_t *hdr, uint32_t *len, uint64_t *stamp)
{
    ldg_store_journal_t *journal = iter->journal;
    uint32_t crc = 0;
    uint32_t res = 0;
    if (LDG_UNLIKELY(iter->pos > iter->group_end || sizeof(*hdr) > iter->group_end - iter->pos)) { return LDG_ERR_IO_FMT; }

    res = journal_reader_rd(journal, iter->seg_end, iter->pos, hdr, sizeof(*hdr));
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    *len = (uint32_t)JOURNAL_GET(hdr->len);
    *stamp = JOURNAL_GET(hdr->stamp);
    if (LDG_UNLIKELY(*stamp < iter->last_stamp || *stamp > journal->saved.stamp || *stamp / journal->conf.seg_span != iter->seg || *len > journal->conf.rec_max || *len > iter->group_end - iter->pos - sizeof(*hdr))) { return LDG_ERR_IO_FMT; }

    res = ldg_store_disk_crc_get(journal->crc_hw, LDG_STORE_DISK_CRC_SEED, hdr, offsetof(journal_frame_t, crc), &crc);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (*len)
    {
        res = journal_reader_rd(journal, iter->seg_end, iter->pos + sizeof(*hdr), journal->frame, *len);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        res = ldg_store_disk_crc_get(journal->crc_hw, crc, journal->frame, *len, &crc);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
    }

    if (LDG_UNLIKELY(JOURNAL_GET(hdr->crc) != crc)) { return LDG_ERR_IO_FMT; }

    return LDG_ERR_AOK;
}

uint32_t ldg_store_journal_iter_next(ldg_store_journal_iter_t *iter, uint32_t *out_kind, uint64_t *out_stamp, void *dst, uint32_t cap, uint32_t *out_len)
{
    journal_frame_t hdr = LDG_STRUCT_ZERO_INIT;
    ldg_store_journal_t *journal = 0x0;
    uint64_t stamp = 0;
    uint32_t len = 0;
    uint32_t res = 0;
    if (LDG_UNLIKELY(!out_kind || !out_stamp || !out_len)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out_kind = 0;
    *out_stamp = 0;
    *out_len = 0;
    if (LDG_UNLIKELY(!iter || (!dst && cap))) { return LDG_ERR_FUNC_ARG_NULL; }

    journal = iter->journal;
    if (LDG_UNLIKELY(!journal || journal->uncertain)) { return LDG_ERR_NOT_INIT; }

    if (LDG_UNLIKELY(iter->generation != journal->saved.generation)) { return LDG_ERR_AGAIN; }

    for (;;)
    {
        if (iter->seg == UINT64_MAX)
        {
            res = journal_iter_seg(iter);
            if (res != LDG_ERR_AOK) { return res; }
        }
        else
        {
            res = journal_reader_sel(journal, iter->seg, iter->seg_end);
            if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
        }

        if (iter->pos == iter->seg_end)
        {
            ++iter->idx;
            iter->seg = UINT64_MAX;
            continue;
        }

        if (iter->pos == iter->group_end)
        {
            res = journal_iter_group(iter);
            if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
        }

        res = journal_iter_frame(iter, &hdr, &len, &stamp);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        if (stamp >= iter->high)
        {
            iter->idx = journal->saved.total + 1;
            iter->seg = UINT64_MAX;
            return LDG_ERR_EOF;
        }

        if (stamp >= iter->low)
        {
            *out_len = len;
            if (cap < len) { return LDG_ERR_BOUNDS; }

            if (len)
            {
                res = ldg_mem_cpy(dst, journal->frame, len);
                if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
            }

            *out_kind = (uint32_t)JOURNAL_GET(hdr.kind);
            *out_stamp = stamp;
        }

        iter->pos += sizeof(hdr) + len;
        iter->last_stamp = stamp;
        if (stamp >= iter->low) { return LDG_ERR_AOK; }
    }
}

uint32_t ldg_store_journal_rollup_get(ldg_store_journal_t *journal, uint64_t seg, void *dst)
{
    journal_mark_t mark = LDG_STRUCT_ZERO_INIT;
    uint64_t idx = 0;
    uint64_t found = 0;
    uint64_t end = 0;
    uint32_t res = 0;
    if (LDG_UNLIKELY(!journal || !dst)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(journal->uncertain)) { return LDG_ERR_NOT_INIT; }

    if (!journal->conf.rollup_size) { return LDG_ERR_UNSUPPORTED; }

    if (seg == UINT64_MAX) { return LDG_ERR_NOT_FOUND; }

    if (seg == journal->work.seg || seg == journal->saved.seg) { return LDG_ERR_BUSY; }

    res = journal_lower_bound(journal, seg, &idx);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (idx == journal->saved.total) { return LDG_ERR_NOT_FOUND; }

    res = journal_idx_get(journal, idx, &found, &end);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (found != seg) { return LDG_ERR_NOT_FOUND; }

    res = journal_reader_sel(journal, seg, end);
    if (res == LDG_ERR_AOK) { res = journal_rd_at(&journal->reader, journal_blk_next(end), &mark, sizeof(mark)); }

    if (res == LDG_ERR_AOK) { res = ldg_store_disk_rd(&journal->reader, journal->candidate, journal->conf.rollup_size); }

    if (res == LDG_ERR_AOK) { res = journal_mark_ck(journal, &mark, JOURNAL_FOOTER_TAG, journal->candidate, journal->conf.rollup_size); }

    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(JOURNAL_GET(mark.seg) != seg || JOURNAL_GET(mark.end) != end)) { return LDG_ERR_IO_FMT; }

    return ldg_mem_cpy(dst, journal->candidate, journal->conf.rollup_size);
}

typedef struct journal_prune
{
    ldg_store_journal_t *journal;
    uint64_t before;
    uint8_t removed;
    uint8_t pudding[7];
} journal_prune_t;

static uint32_t journal_orphan_remove_cb(void *user, const char *name)
{
    journal_prune_t *prune = user;
    const char prefix[] = "seg-";
    uint64_t seg = 0;
    uint32_t idx = 0;
    uint32_t digit = 0;
    uint32_t res = 0;
    uint8_t ch = 0;

    for (idx = 0; idx < sizeof(prefix) - LDG_STR_TERM_SIZE; ++idx) { if (name[idx] != prefix[idx]) { return LDG_ERR_AOK; } }
    name += sizeof(prefix) - LDG_STR_TERM_SIZE;
    for (idx = 0; idx < JOURNAL_NAME_DIGITS; ++idx)
    {
        ch = (uint8_t)name[idx];
        if (ch >= '0' && ch <= '9') { digit = ch - '0'; }
        else if (ch >= 'a' && ch <= 'f') { digit = ch - 'a' + LDG_BASE_DEC; }
        else { return LDG_ERR_AOK; }

        seg = (seg << LDG_NIBBLE_BITS) | digit;
    }
    if (name[idx] || seg >= prune->before || seg == prune->journal->saved.seg) { return LDG_ERR_AOK; }

    res = journal_path_get(prune->journal, seg);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_io_path_destroy(prune->journal->path);
    if (res == LDG_ERR_IO_NOT_FOUND) { return LDG_ERR_AOK; }

    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    prune->removed = LDG_TRUTH_TRUE;
    return LDG_ERR_AOK;
}

uint32_t ldg_store_journal_prune(ldg_store_journal_t *journal, uint64_t seg_before)
{
    journal_prune_t prune = { .journal = journal, .before = seg_before };
    uint64_t first = 0;
    uint64_t idx = 0;
    uint64_t seg = 0;
    uint64_t end = 0;
    uint32_t res = 0;
    if (LDG_UNLIKELY(!journal)) { return LDG_ERR_FUNC_ARG_NULL; }

    res = ldg_store_journal_sync(journal);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = journal_lower_bound(journal, seg_before, &first);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (first != journal->saved.first)
    {
        journal->work.first = first;
        res = journal_desc_wr(journal);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK))
        {
            journal->work.first = journal->saved.first;
            return res;
        }
    }

    if (!seg_before && first == journal->saved.reclaimed) { return LDG_ERR_AOK; }

    if (journal->saved.reclaimed != first)
    {
        res = ldg_store_disk_close(&journal->reader);
        journal->reader_seg = UINT64_MAX;
        journal->reader_len = 0;
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
    }

    for (idx = journal->saved.reclaimed; idx < first; ++idx)
    {
        res = journal_idx_get(journal, idx, &seg, &end);
        if (res == LDG_ERR_AOK) { res = journal_path_get(journal, seg); }

        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        res = ldg_io_path_destroy(journal->path);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK && res != LDG_ERR_IO_NOT_FOUND)) { return res; }
    }
    do
    {
        prune.removed = LDG_TRUTH_FALSE;
        res = ldg_store_disk_dir_each(journal->dir, journal->buff, sizeof(journal->buff), journal_orphan_remove_cb, &prune);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
    } while (prune.removed);
    res = ldg_store_disk_dir_sync(journal->dir);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (journal->saved.reclaimed == first) { return ldg_store_disk_prefix_reclaim(&journal->idx, first * JOURNAL_BLK_SIZE); }

    journal->work.reclaimed = first;
    res = journal_desc_wr(journal);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK))
    {
        journal->work.reclaimed = journal->saved.reclaimed;
        return res;
    }

    return ldg_store_disk_prefix_reclaim(&journal->idx, first * JOURNAL_BLK_SIZE);
}
