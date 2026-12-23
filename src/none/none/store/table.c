#include <stddef.h>
#include <stdint.h>
#include <dangling/core/arith.h>
#include <dangling/core/bits.h>
#include <dangling/core/err.h>
#include <dangling/io/path.h>
#include <dangling/mem/cpy.h>
#include <dangling/store/table.h>
#include <dangling/str/str.h>
#include "disk.h"

#define TABLE_MAGIC UINT64_C(0x454c42415447444c)
#define TABLE_LOCK_MAGIC UINT64_C(0x4b434f4c5447444c)
#define TABLE_FMT_REV 1U
#define TABLE_SCHEMA_REV_DEFAULT 1U
#define TABLE_LOCK_SUFFIX ".ldg-lock"
#define TABLE_TEMP_SUFFIX ".ldg-new"
#define TABLE_XFER_MAX (64U * LDG_KIB)
#define TABLE_ID_SLOT_BITS (sizeof(uint32_t) * LDG_BYTE_BITS)
#define TABLE_HDR_POS 0U

typedef struct table_hdr
{
    uint64_t magic;
    uint32_t fmt_rev;
    uint32_t schema_rev;
    uint32_t rec_size;
    uint32_t rec_cap;
    uint64_t generation;
    uint32_t live;
    uint32_t extent;
    uint64_t meta_size;
    uint64_t payload_size;
    uint32_t body_crc;
    uint32_t hdr_crc;
} table_hdr_t;

struct ldg_store_table
{
    ldg_io_file_t lock;
    uint32_t *generation;
    uint32_t *vacant;
    uint8_t *occupied;
    uint8_t *rec;
    uint8_t *buff;
    uint64_t snapshot_generation;
    uint32_t rec_size;
    uint32_t rec_cap;
    uint32_t schema_rev;
    uint32_t extent;
    uint32_t live;
    uint32_t vacant_cunt;
    char dir[LDG_IO_PATH_MAX];
    char path[LDG_IO_PATH_MAX];
    char temp[LDG_IO_PATH_MAX];
    uint8_t dirty;
    uint8_t uncertain;
    uint8_t crc_hw;
    uint8_t pudding[5];
};

static uint64_t table_mask_size_get(uint32_t slots)
{
    return ((uint64_t)slots + LDG_BYTE_BITS - 1) / LDG_BYTE_BITS;
}

static uint8_t table_occupied_is(const ldg_store_table_t *table, uint32_t slot)
{
    return (table->occupied[slot / LDG_BYTE_BITS] & LDG_BIT(slot % LDG_BYTE_BITS)) != 0;
}

static uint8_t* table_rec_addr_get(const ldg_store_table_t *table, uint32_t slot)
{
    return table->rec + (uint64_t)slot * table->rec_size;
}

uint32_t ldg_store_table_conf_default_get(ldg_store_table_conf_t *out)
{
    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = (ldg_store_table_conf_t) { .schema_rev = TABLE_SCHEMA_REV_DEFAULT };
    return LDG_ERR_AOK;
}

uint32_t ldg_store_table_pool_size_get(const ldg_store_table_conf_t *conf, uint64_t *out)
{
    uint64_t payload = 0;
    uint64_t size = 0;
    uint64_t buff_size = 0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0;
    if (LDG_UNLIKELY(!conf || !conf->path)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!conf->path[0] || !conf->rec_size || !conf->rec_cap || conf->rec_cap == UINT32_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    payload = (uint64_t)conf->rec_cap * conf->rec_size;
    buff_size = payload;
    if (buff_size > TABLE_XFER_MAX) { buff_size = TABLE_XFER_MAX; }

    if (conf->rec_size > TABLE_XFER_MAX) { buff_size = 0; }

    size = sizeof(ldg_store_table_t) + (uint64_t)conf->rec_cap * (sizeof(uint32_t) + sizeof(uint32_t)) + table_mask_size_get(conf->rec_cap) + buff_size;
    res = ldg_arith_uint64_add(size, payload, out);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { *out = 0; }

    return res;
}

static uint32_t table_suffix_ck(const char *path, uint64_t len, const char *suffix, uint64_t suffix_len)
{
    uint32_t order = 0;
    uint32_t res = 0;

    if (len < suffix_len) { return LDG_ERR_AOK; }

    res = ldg_str_case_cmp(path + len - suffix_len, suffix, suffix_len, &order);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(order == LDG_ARITH_ORD_EQ)) { return LDG_ERR_FUNC_ARG_INVALID; }

    return LDG_ERR_AOK;
}

static uint32_t table_lock_open(ldg_store_table_t *table, const char *path)
{
    uint64_t len = 0;
    uint32_t res = 0;

    res = ldg_store_disk_path_get(path, table->path);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_io_path_parent_get(table->path, table->dir, sizeof(table->dir));
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_str_len_get(table->path, sizeof(table->path), &len);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(len + sizeof(TABLE_LOCK_SUFFIX) > sizeof(table->temp))) { return LDG_ERR_STR_TRUNC; }

    res = table_suffix_ck(table->path, len, TABLE_LOCK_SUFFIX, sizeof(TABLE_LOCK_SUFFIX) - LDG_STR_TERM_SIZE);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = table_suffix_ck(table->path, len, TABLE_TEMP_SUFFIX, sizeof(TABLE_TEMP_SUFFIX) - LDG_STR_TERM_SIZE);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_mem_cpy(table->temp, table->path, len);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_mem_cpy(table->temp + len, TABLE_LOCK_SUFFIX, sizeof(TABLE_LOCK_SUFFIX));
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_store_disk_lock(table->temp, table->dir, &table->lock);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    return ldg_mem_cpy(table->temp + len, TABLE_TEMP_SUFFIX, sizeof(TABLE_TEMP_SUFFIX));
}

static uint32_t table_disk_xfer(const ldg_store_table_t *table, ldg_io_file_t *file, uint8_t *data, uint64_t len, uint8_t wr, uint32_t *crc)
{
    uint32_t res = 0;

    if (!len) { return LDG_ERR_AOK; }

    if (wr) { res = ldg_store_disk_wr(file, data, len); }
    else { res = ldg_store_disk_rd(file, data, len); }

    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    return ldg_store_disk_crc_get(table->crc_hw, *crc, data, len, crc);
}

static uint32_t table_sparse_xfer(ldg_store_table_t *table, uint32_t begin, uint32_t end, uint8_t pack)
{
    uint8_t *buff = table->buff;
    uint32_t slot = 0;
    uint32_t res = 0;

    for (slot = begin; slot < end; slot++)
    {
        if (table_occupied_is(table, slot) == LDG_TRUTH_FALSE) { continue; }

        if (pack) { res = ldg_mem_cpy(buff, table_rec_addr_get(table, slot), table->rec_size); }
        else { res = ldg_mem_cpy(table_rec_addr_get(table, slot), buff, table->rec_size); }

        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        buff += table->rec_size;
    }
    return LDG_ERR_AOK;
}

static uint32_t table_payload_xfer(ldg_store_table_t *table, ldg_io_file_t *file, uint8_t wr, uint32_t *crc)
{
    uint8_t *data = 0x0;
    uint32_t begin = 0;
    uint32_t end = 0;
    uint32_t slot = 0;
    uint32_t slots = 0;
    uint32_t live = 0;
    uint32_t res = 0;

    if (table->live == table->extent) { return table_disk_xfer(table, file, table->rec, (uint64_t)table->live * table->rec_size, wr, crc); }

    slots = (uint32_t)(TABLE_XFER_MAX / table->rec_size);
    if (!slots) { slots = 1; }

    while (begin < table->extent)
    {
        end = table->extent;
        if (end - begin > slots) { end = begin + slots; }

        live = 0;
        for (slot = begin; slot < end; slot++) { live += table_occupied_is(table, slot); }
        if (live)
        {
            data = table_rec_addr_get(table, begin);
            if (live != end - begin)
            {
                data = table->buff;
                if (wr)
                {
                    res = table_sparse_xfer(table, begin, end, LDG_TRUTH_TRUE);
                    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
                }
            }

            res = table_disk_xfer(table, file, data, (uint64_t)live * table->rec_size, wr, crc);
            if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

            if (!wr && live != end - begin)
            {
                res = table_sparse_xfer(table, begin, end, LDG_TRUTH_FALSE);
                if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
            }
        }

        begin = end;
    }
    return LDG_ERR_AOK;
}

static uint32_t table_slot_restore(ldg_store_table_t *table)
{
    uint32_t slot = 0;
    uint32_t live = 0;
    uint32_t used_bits = table->extent % LDG_BYTE_BITS;

    if (used_bits && (table->occupied[table->extent / LDG_BYTE_BITS] >> used_bits)) { return LDG_ERR_IO_FMT; }

    for (slot = 0; slot < table->extent; slot++)
    {
        if (LDG_UNLIKELY(!table->generation[slot])) { return LDG_ERR_IO_FMT; }

        if (table_occupied_is(table, slot) == LDG_TRUTH_TRUE) { live++; }
        else if (table->generation[slot] != UINT32_MAX) { table->vacant[table->vacant_cunt++] = slot; }
    }
    if (LDG_UNLIKELY(live != table->live)) { return LDG_ERR_IO_FMT; }

    return LDG_ERR_AOK;
}

static uint32_t table_img_xfer(ldg_store_table_t *table, ldg_io_file_t *file, uint8_t wr, uint32_t *crc)
{
    uint32_t res = 0;

    *crc = 0;
    res = table_disk_xfer(table, file, (uint8_t *)table->generation, (uint64_t)table->extent * sizeof(*table->generation), wr, crc);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = table_disk_xfer(table, file, table->occupied, table_mask_size_get(table->extent), wr, crc);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (!wr)
    {
        res = table_slot_restore(table);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
    }

    return table_payload_xfer(table, file, wr, crc);
}

static uint32_t table_img_rd(ldg_store_table_t *table, ldg_io_file_t *file)
{
    table_hdr_t hdr = LDG_STRUCT_ZERO_INIT;
    ldg_io_info_t info = LDG_STRUCT_ZERO_INIT;
    uint32_t crc = 0;
    uint32_t res = 0;

    res = ldg_store_disk_rd(file, &hdr, sizeof(hdr));
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_store_disk_crc_get(table->crc_hw, LDG_STORE_DISK_CRC_SEED, &hdr, offsetof(table_hdr_t, hdr_crc), &crc);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(hdr.magic != TABLE_MAGIC || hdr.hdr_crc != crc)) { return LDG_ERR_IO_FMT; }

    if (LDG_UNLIKELY(hdr.fmt_rev != TABLE_FMT_REV)) { return LDG_ERR_UNSUPPORTED; }

    if (LDG_UNLIKELY(hdr.schema_rev != table->schema_rev || hdr.rec_size != table->rec_size || hdr.rec_cap != table->rec_cap)) { return LDG_ERR_INVALID; }

    if (LDG_UNLIKELY(!hdr.generation || hdr.live > hdr.extent || hdr.extent > table->rec_cap)) { return LDG_ERR_IO_FMT; }

    if (LDG_UNLIKELY(hdr.meta_size != (uint64_t)hdr.extent * sizeof(*table->generation) + table_mask_size_get(hdr.extent))) { return LDG_ERR_IO_FMT; }

    if (LDG_UNLIKELY(hdr.payload_size != (uint64_t)hdr.live * table->rec_size)) { return LDG_ERR_IO_FMT; }

    res = ldg_io_file_info_get(file, &info);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(info.size != sizeof(hdr) + hdr.meta_size + hdr.payload_size)) { return LDG_ERR_IO_FMT; }

    table->extent = hdr.extent;
    table->live = hdr.live;
    table->snapshot_generation = hdr.generation;
    res = table_img_xfer(table, file, LDG_TRUTH_FALSE, &crc);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(crc != hdr.body_crc)) { return LDG_ERR_IO_FMT; }

    return LDG_ERR_AOK;
}

static uint32_t table_img_wr(ldg_store_table_t *table, ldg_io_file_t *file)
{
    table_hdr_t hdr = LDG_STRUCT_ZERO_INIT;
    uint32_t res = 0;

    hdr.magic = TABLE_MAGIC;
    hdr.fmt_rev = TABLE_FMT_REV;
    hdr.schema_rev = table->schema_rev;
    hdr.rec_size = table->rec_size;
    hdr.rec_cap = table->rec_cap;
    hdr.generation = table->snapshot_generation + 1;
    hdr.live = table->live;
    hdr.extent = table->extent;
    hdr.meta_size = (uint64_t)table->extent * sizeof(*table->generation) + table_mask_size_get(table->extent);
    hdr.payload_size = (uint64_t)table->live * table->rec_size;

    res = ldg_io_file_seek(file, sizeof(hdr), LDG_IO_SEEK_START);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = table_img_xfer(table, file, LDG_TRUTH_TRUE, &hdr.body_crc);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_store_disk_crc_get(table->crc_hw, LDG_STORE_DISK_CRC_SEED, &hdr, offsetof(table_hdr_t, hdr_crc), &hdr.hdr_crc);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_io_file_seek(file, TABLE_HDR_POS, LDG_IO_SEEK_START);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_store_disk_wr(file, &hdr, sizeof(hdr));
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    return ldg_io_file_commit(file);
}

uint32_t ldg_store_table_ckpt(ldg_store_table_t *table)
{
    ldg_io_file_t file = LDG_STRUCT_ZERO_INIT;
    uint32_t res = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!table)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(table->uncertain)) { return LDG_ERR_NOT_INIT; }

    if (LDG_UNLIKELY(table->snapshot_generation == UINT64_MAX)) { return LDG_ERR_OVERFLOW; }

    res = ldg_io_path_destroy(table->temp);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK && res != LDG_ERR_IO_NOT_FOUND)) { return res; }

    res = ldg_store_disk_open(table->temp, LDG_IO_WR_ONLY | LDG_IO_CREATE | LDG_IO_EXCLUSIVE, &file);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    ret = table_img_wr(table, &file);
    res = ldg_store_disk_close(&file);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    res = ldg_store_disk_publish(table->temp, table->path, table->dir, &table->uncertain);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    table->snapshot_generation++;
    table->dirty = LDG_TRUTH_FALSE;
    return LDG_ERR_AOK;
}

uint32_t ldg_store_table_sync(ldg_store_table_t *table)
{
    if (LDG_UNLIKELY(!table)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(table->uncertain)) { return LDG_ERR_NOT_INIT; }

    if (!table->dirty) { return LDG_ERR_AOK; }

    return ldg_store_table_ckpt(table);
}

static uint32_t table_img_open(ldg_store_table_t *table)
{
    ldg_io_file_t file = LDG_STRUCT_ZERO_INIT;
    ldg_io_info_t info = LDG_STRUCT_ZERO_INIT;
    uint64_t marker = 0;
    uint32_t res = 0;
    uint32_t ret = 0;

    res = ldg_io_file_info_get(&table->lock, &info);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_store_disk_open(table->path, LDG_IO_RD_ONLY, &file);
    if (res == LDG_ERR_IO_NOT_FOUND)
    {
        if (LDG_UNLIKELY(info.size)) { return LDG_ERR_IO_FMT; }

        res = ldg_store_table_ckpt(table);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
    }
    else
    {
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        ret = table_img_rd(table, &file);
        res = ldg_store_disk_close(&file);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }
    }

    if (info.size == sizeof(marker))
    {
        res = ldg_store_disk_rd(&table->lock, &marker, sizeof(marker));
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
    }

    if (marker != TABLE_LOCK_MAGIC)
    {
        marker = TABLE_LOCK_MAGIC;
        res = ldg_io_file_seek(&table->lock, 0, LDG_IO_SEEK_START);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        res = ldg_store_disk_wr(&table->lock, &marker, sizeof(marker));
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        if (info.size > sizeof(marker))
        {
            res = ldg_io_file_truncate(&table->lock, sizeof(marker));
            if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
        }
    }

    return ldg_io_file_commit(&table->lock);
}

uint32_t ldg_store_table_create(ldg_mem_pool_t *pool, const ldg_store_table_conf_t *conf, ldg_store_table_t **out)
{
    ldg_store_table_t *table = 0x0;
    void *arena = 0x0;
    uint64_t size = 0;
    uint32_t res = 0;
    uint32_t ret = 0;
    uint8_t var = 0;
    uint8_t crc_hw = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0x0;
    if (LDG_UNLIKELY(!pool)) { return LDG_ERR_FUNC_ARG_NULL; }

    ret = ldg_store_table_pool_size_get(conf, &size);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    crc_hw = ldg_store_disk_crc_hw_is();
    if (LDG_UNLIKELY(crc_hw != LDG_TRUTH_TRUE && crc_hw != LDG_TRUTH_FALSE)) { return crc_hw; }

    var = ldg_mem_pool_var_is(pool);
    if (LDG_UNLIKELY(var == LDG_TRUTH_FALSE)) { return LDG_ERR_MEM_POOL_INVALID; }

    if (LDG_UNLIKELY(var != LDG_TRUTH_TRUE)) { return var; }

    res = ldg_mem_pool_alloc(pool, size, &arena);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    table = arena;
    table->generation = (uint32_t *)(table + 1);
    table->vacant = table->generation + conf->rec_cap;
    table->occupied = (uint8_t *)(table->vacant + conf->rec_cap);
    table->rec = table->occupied + table_mask_size_get(conf->rec_cap);
    table->buff = table->rec + (uint64_t)conf->rec_size * conf->rec_cap;
    table->rec_size = conf->rec_size;
    table->rec_cap = conf->rec_cap;
    table->schema_rev = conf->schema_rev;
    table->crc_hw = crc_hw;
    table->lock.handle = LDG_IO_FILE_HANDLE_NONE;
    ret = table_lock_open(table, conf->path);
    if (ret == LDG_ERR_AOK) { ret = table_img_open(table); }

    if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
    {
        res = ldg_store_disk_close(&table->lock);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        return ret;
    }

    *out = table;
    return LDG_ERR_AOK;
}

uint32_t ldg_store_table_uncreate(ldg_store_table_t **table)
{
    uint32_t res = 0;

    if (LDG_UNLIKELY(!table || !*table)) { return LDG_ERR_FUNC_ARG_NULL; }

    res = ldg_store_disk_close(&(*table)->lock);
    *table = 0x0;
    return res;
}

uint32_t ldg_store_table_rec_add(ldg_store_table_t *table, const void *src, uint64_t *out)
{
    uint32_t slot = 0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0;
    if (LDG_UNLIKELY(!table || !src)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(table->uncertain)) { return LDG_ERR_NOT_INIT; }

    slot = table->extent;
    if (table->vacant_cunt) { slot = table->vacant[table->vacant_cunt - 1]; }

    if (LDG_UNLIKELY(slot >= table->rec_cap)) { return LDG_ERR_FULL; }

    res = ldg_mem_cpy(table_rec_addr_get(table, slot), src, table->rec_size);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (slot == table->extent) { table->extent++; }
    else { table->vacant_cunt--; }

    table->generation[slot]++;
    table->occupied[slot / LDG_BYTE_BITS] |= (uint8_t)LDG_BIT(slot % LDG_BYTE_BITS);
    table->live++;
    table->dirty = LDG_TRUTH_TRUE;
    *out = ((uint64_t)table->generation[slot] << TABLE_ID_SLOT_BITS) | slot;
    return LDG_ERR_AOK;
}

uint8_t ldg_store_table_rec_alive_is(const ldg_store_table_t *table, uint64_t id)
{
    uint32_t slot = (uint32_t)id;

    if (LDG_UNLIKELY(!table)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (slot >= table->extent || table->generation[slot] != (uint32_t)(id >> TABLE_ID_SLOT_BITS)) { return LDG_TRUTH_FALSE; }

    return table_occupied_is(table, slot);
}

uint32_t ldg_store_table_rec_set(ldg_store_table_t *table, uint64_t id, const void *src)
{
    uint32_t res = 0;

    if (LDG_UNLIKELY(!table || !src)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(table->uncertain)) { return LDG_ERR_NOT_INIT; }

    if (LDG_UNLIKELY(ldg_store_table_rec_alive_is(table, id) != LDG_TRUTH_TRUE)) { return LDG_ERR_NOT_FOUND; }

    res = ldg_mem_cpy(table_rec_addr_get(table, (uint32_t)id), src, table->rec_size);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    table->dirty = LDG_TRUTH_TRUE;
    return LDG_ERR_AOK;
}

uint32_t ldg_store_table_rec_get(const ldg_store_table_t *table, uint64_t id, void *dst)
{
    if (LDG_UNLIKELY(!table || !dst)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(ldg_store_table_rec_alive_is(table, id) != LDG_TRUTH_TRUE)) { return LDG_ERR_NOT_FOUND; }

    return ldg_mem_cpy(dst, table_rec_addr_get(table, (uint32_t)id), table->rec_size);
}

uint32_t ldg_store_table_rec_remove(ldg_store_table_t *table, uint64_t id)
{
    uint32_t slot = (uint32_t)id;

    if (LDG_UNLIKELY(!table)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(table->uncertain)) { return LDG_ERR_NOT_INIT; }

    if (LDG_UNLIKELY(ldg_store_table_rec_alive_is(table, id) != LDG_TRUTH_TRUE)) { return LDG_ERR_NOT_FOUND; }

    table->occupied[slot / LDG_BYTE_BITS] &= (uint8_t) ~LDG_BIT(slot % LDG_BYTE_BITS);
    if (table->generation[slot] < UINT32_MAX) { table->vacant[table->vacant_cunt++] = slot; }

    table->live--;
    table->dirty = LDG_TRUTH_TRUE;
    return LDG_ERR_AOK;
}

uint32_t ldg_store_table_rec_next(const ldg_store_table_t *table, uint32_t *cursor, uint64_t *out)
{
    uint32_t slot = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0;
    if (LDG_UNLIKELY(!table || !cursor)) { return LDG_ERR_FUNC_ARG_NULL; }

    for (slot = *cursor; slot < table->extent; slot++) { if (table_occupied_is(table, slot) == LDG_TRUTH_TRUE)
        {
            *cursor = slot + 1;
            *out = ((uint64_t)table->generation[slot] << TABLE_ID_SLOT_BITS) | slot;
            return LDG_ERR_AOK;
        }
    }
    *cursor = table->extent;
    return LDG_ERR_EOF;
}

uint32_t ldg_store_table_rec_cunt_get(const ldg_store_table_t *table)
{
    if (LDG_UNLIKELY(!table)) { return UINT32_MAX; }

    return table->live;
}
