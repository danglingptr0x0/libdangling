#include <stdint.h>

#include <dangling/store/datapack.h>
#include <dangling/core/bits.h>
#include <dangling/core/err.h>
#include <dangling/core/macros.h>
#include <dangling/hash/fnv.h>
#include <dangling/io/file.h>
#include <dangling/mem/alloc.h>
#include <dangling/mem/cpy.h>
#include <dangling/str/str.h>

#define LDG_STORE_DATAPACK_IDENT "DANGPACK"
#define LDG_STORE_DATAPACK_IDENT_LEN 8
#define LDG_STORE_DATAPACK_REV 1
#define LDG_STORE_DATAPACK_ALIGN_MASK (LDG_STORE_DATAPACK_ALIGN - 1)
#define LDG_STORE_DATAPACK_HDR_OFF 0
#define LDG_STORE_DATAPACK_ENTRY_SIZE 64

struct ldg_store_datapack
{
    ldg_store_datapack_hdr_t hdr;
    uint64_t content_off;
    uint64_t slot_cunt;
    ldg_store_datapack_entry_t *entry;
    ldg_io_file_t *file;
    uint8_t *buff;
};

static void datapack_dword_put(uint8_t **pos, uint32_t val)
{
    uint8_t *dst = *pos;
    uint32_t idx = 0;

    for (idx = 0; idx < sizeof(uint32_t); idx++) { dst[idx] = (uint8_t)(val >> (idx * LDG_BYTE_BITS)); }

    *pos = dst + sizeof(uint32_t);
}

static void datapack_qword_put(uint8_t **pos, uint64_t val)
{
    uint8_t *dst = *pos;
    uint32_t idx = 0;

    for (idx = 0; idx < sizeof(uint64_t); idx++) { dst[idx] = (uint8_t)(val >> (idx * LDG_BYTE_BITS)); }

    *pos = dst + sizeof(uint64_t);
}

static uint32_t datapack_dword_get(const uint8_t **pos)
{
    const uint8_t *src = *pos;
    uint32_t val = 0;
    uint32_t idx = 0;

    for (idx = 0; idx < sizeof(uint32_t); idx++) { val |= (uint32_t)src[idx] << (idx * LDG_BYTE_BITS); }

    *pos = src + sizeof(uint32_t);

    return val;
}

static uint64_t datapack_qword_get(const uint8_t **pos)
{
    const uint8_t *src = *pos;
    uint64_t val = 0;
    uint32_t idx = 0;

    for (idx = 0; idx < sizeof(uint64_t); idx++) { val |= (uint64_t)src[idx] << (idx * LDG_BYTE_BITS); }

    *pos = src + sizeof(uint64_t);

    return val;
}

static uint64_t datapack_span_get(uint64_t size)
{
    return (size + LDG_STORE_DATAPACK_ALIGN_MASK) & ~(uint64_t)LDG_STORE_DATAPACK_ALIGN_MASK;
}

static uint8_t datapack_align_ok_is(uint64_t val)
{
    if ((val & LDG_STORE_DATAPACK_ALIGN_MASK) == 0) { return LDG_TRUTH_TRUE; }

    return LDG_TRUTH_FALSE;
}

static uint8_t datapack_hdr_ok_is(const ldg_store_datapack_hdr_t *hdr)
{
    if (hdr->align != LDG_STORE_DATAPACK_ALIGN) { return LDG_TRUTH_FALSE; }

    if (hdr->entry_cap == 0 || hdr->entry_cap > LDG_STORE_DATAPACK_ENTRY_CAP_MAX || hdr->entry_cunt > hdr->entry_cap) { return LDG_TRUTH_FALSE; }

    if (hdr->cap == 0 || datapack_align_ok_is(hdr->cap) != LDG_TRUTH_TRUE) { return LDG_TRUTH_FALSE; }

    if (hdr->item_size > hdr->cap || datapack_align_ok_is(hdr->item_size) != LDG_TRUTH_TRUE) { return LDG_TRUTH_FALSE; }

    if (hdr->used > hdr->cap || datapack_align_ok_is(hdr->used) != LDG_TRUTH_TRUE) { return LDG_TRUTH_FALSE; }

    return LDG_TRUTH_TRUE;
}

static uint32_t datapack_blk_rd(ldg_io_file_t *file, uint64_t off, void *buff, uint64_t len)
{
    uint64_t got = 0;
    uint32_t res = 0;

    res = ldg_io_file_seek(file, off, LDG_IO_SEEK_START);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_io_file_rd(file, buff, len, &got);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(got != len)) { return LDG_ERR_IO_RD; }

    return LDG_ERR_AOK;
}

static uint32_t datapack_blk_wr(ldg_io_file_t *file, uint64_t off, const void *buff, uint64_t len)
{
    uint64_t amount = 0;
    uint32_t res = 0;

    res = ldg_io_file_seek(file, off, LDG_IO_SEEK_START);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_io_file_wr(file, buff, len, &amount);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(amount != len)) { return LDG_ERR_IO_WR; }

    return LDG_ERR_AOK;
}

static uint32_t datapack_hdr_wr(uint8_t *buff, const ldg_store_datapack_hdr_t *hdr)
{
    uint8_t *pos = buff;
    uint32_t cksum = 0;
    uint32_t res = 0;

    res = ldg_mem_zero(buff, LDG_STORE_DATAPACK_ALIGN);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_mem_cpy(pos, LDG_STORE_DATAPACK_IDENT, LDG_STORE_DATAPACK_IDENT_LEN);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    pos += LDG_STORE_DATAPACK_IDENT_LEN;
    datapack_dword_put(&pos, hdr->rev);
    datapack_dword_put(&pos, hdr->align);
    datapack_qword_put(&pos, hdr->item_size);
    datapack_qword_put(&pos, hdr->cap);
    datapack_qword_put(&pos, hdr->used);
    datapack_qword_put(&pos, hdr->entry_cap);
    datapack_qword_put(&pos, hdr->entry_cunt);

    res = ldg_hash_fnv1a_32_compute(buff, (uint64_t)(pos - buff), &cksum);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    datapack_dword_put(&pos, cksum);

    return LDG_ERR_AOK;
}

static uint32_t datapack_hdr_rd(const uint8_t *buff, ldg_store_datapack_hdr_t *out)
{
    const uint8_t *pos = buff;
    uint32_t cksum = 0;
    uint32_t cmp = 0;
    uint32_t res = 0;

    res = ldg_mem_cmp(buff, LDG_STORE_DATAPACK_IDENT, LDG_STORE_DATAPACK_IDENT_LEN, &cmp);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(cmp != LDG_MEM_ORD_EQ)) { return LDG_ERR_INVALID; }

    pos += LDG_STORE_DATAPACK_IDENT_LEN;
    out->rev = datapack_dword_get(&pos);
    if (LDG_UNLIKELY(out->rev != LDG_STORE_DATAPACK_REV)) { return LDG_ERR_UNSUPPORTED; }

    out->align = datapack_dword_get(&pos);
    out->item_size = datapack_qword_get(&pos);
    out->cap = datapack_qword_get(&pos);
    out->used = datapack_qword_get(&pos);
    out->entry_cap = datapack_qword_get(&pos);
    out->entry_cunt = datapack_qword_get(&pos);

    res = ldg_hash_fnv1a_32_compute(buff, (uint64_t)(pos - buff), &cksum);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(cksum != datapack_dword_get(&pos))) { return LDG_ERR_INVALID; }

    if (LDG_UNLIKELY(datapack_hdr_ok_is(out) != LDG_TRUTH_TRUE)) { return LDG_ERR_INVALID; }

    return LDG_ERR_AOK;
}

static void datapack_entry_wr(uint8_t *buff, const ldg_store_datapack_entry_t *entry)
{
    uint8_t *pos = buff;

    datapack_qword_put(&pos, entry->id);
    datapack_qword_put(&pos, entry->off);
    datapack_qword_put(&pos, entry->size);
    datapack_qword_put(&pos, entry->orig_size);
    datapack_dword_put(&pos, entry->cksum);
    datapack_dword_put(&pos, entry->orig_cksum);
    datapack_dword_put(&pos, entry->kind);
}

static void datapack_entry_rd(const uint8_t *buff, ldg_store_datapack_entry_t *out)
{
    const uint8_t *pos = buff;

    out->id = datapack_qword_get(&pos);
    out->off = datapack_qword_get(&pos);
    out->size = datapack_qword_get(&pos);
    out->orig_size = datapack_qword_get(&pos);
    out->cksum = datapack_dword_get(&pos);
    out->orig_cksum = datapack_dword_get(&pos);
    out->kind = datapack_dword_get(&pos);
}

static uint8_t datapack_entry_ok_is(const ldg_store_datapack_t *datapack, uint64_t idx)
{
    const ldg_store_datapack_entry_t *entry = &datapack->entry[idx];

    if (entry->id == UINT64_MAX) { return LDG_TRUTH_TRUE; }

    if (entry->kind > LDG_STORE_DATAPACK_KIND_DEFLATE || entry->size == 0 || entry->size > datapack->hdr.cap) { return LDG_TRUTH_FALSE; }

    if (datapack_align_ok_is(entry->off) != LDG_TRUTH_TRUE || entry->off > datapack->hdr.cap - datapack_span_get(entry->size)) { return LDG_TRUTH_FALSE; }

    if (datapack->hdr.item_size == 0) { return LDG_TRUTH_TRUE; }

    if (entry->size > datapack->hdr.item_size || entry->off != idx * datapack->hdr.item_size) { return LDG_TRUTH_FALSE; }

    return LDG_TRUTH_TRUE;
}

static uint32_t datapack_entry_span_rd(ldg_store_datapack_t *datapack)
{
    uint64_t idx = 0;
    uint64_t cunt = 0;
    uint64_t off = LDG_STORE_DATAPACK_ALIGN;
    uint64_t fill = 0;
    uint32_t res = 0;

    while (idx < datapack->hdr.entry_cap)
    {
        res = datapack_blk_rd(datapack->file, off, datapack->buff, LDG_STORE_DATAPACK_ALIGN);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        for (fill = 0; fill < LDG_STORE_DATAPACK_ALIGN && idx < datapack->hdr.entry_cap; fill += LDG_STORE_DATAPACK_ENTRY_SIZE)
        {
            datapack_entry_rd(datapack->buff + fill, &datapack->entry[idx]);
            if (LDG_UNLIKELY(datapack_entry_ok_is(datapack, idx) != LDG_TRUTH_TRUE)) { return LDG_ERR_INVALID; }

            if (datapack->entry[idx].id != UINT64_MAX) { cunt++; }

            idx++;
        }

        off += LDG_STORE_DATAPACK_ALIGN;
    }

    if (LDG_UNLIKELY(cunt != datapack->hdr.entry_cunt)) { return LDG_ERR_INVALID; }

    return LDG_ERR_AOK;
}

static uint32_t datapack_entry_span_wr(ldg_store_datapack_t *datapack)
{
    uint64_t idx = 0;
    uint64_t off = LDG_STORE_DATAPACK_ALIGN;
    uint64_t fill = 0;
    uint32_t res = 0;

    while (idx < datapack->hdr.entry_cap)
    {
        res = ldg_mem_zero(datapack->buff, LDG_STORE_DATAPACK_ALIGN);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        for (fill = 0; fill < LDG_STORE_DATAPACK_ALIGN && idx < datapack->hdr.entry_cap; fill += LDG_STORE_DATAPACK_ENTRY_SIZE)
        {
            datapack_entry_wr(datapack->buff + fill, &datapack->entry[idx]);
            idx++;
        }

        res = datapack_blk_wr(datapack->file, off, datapack->buff, LDG_STORE_DATAPACK_ALIGN);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        off += LDG_STORE_DATAPACK_ALIGN;
    }

    return LDG_ERR_AOK;
}

static uint32_t datapack_entry_find(const ldg_store_datapack_t *datapack, uint64_t id, uint64_t *out)
{
    uint64_t cunt = datapack->slot_cunt;
    uint64_t idx = 0;

    if (datapack->hdr.item_size == 0 && id != UINT64_MAX) { cunt = datapack->hdr.entry_cunt; }

    for (idx = 0; idx < cunt; idx++) { if (datapack->entry[idx].id == id)
        {
            *out = idx;
            return LDG_ERR_AOK;
        }
    }

    return LDG_ERR_NOT_FOUND;
}

static uint32_t datapack_span_ck(const ldg_store_datapack_entry_t *entry, uint64_t off, const void *buff, uint64_t len)
{
    uint64_t span = datapack_span_get(entry->size);

    if (LDG_UNLIKELY(datapack_align_ok_is(off) != LDG_TRUTH_TRUE || datapack_align_ok_is(len) != LDG_TRUTH_TRUE || datapack_align_ok_is((uint64_t)(uintptr_t)buff) != LDG_TRUTH_TRUE)) { return LDG_ERR_MEM_ALIGNMENT; }

    if (LDG_UNLIKELY(len == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(off >= span || len > span - off)) { return LDG_ERR_BOUNDS; }

    return LDG_ERR_AOK;
}

static uint32_t datapack_buff_ck(const void *buff, uint64_t buff_size)
{
    if (LDG_UNLIKELY(!buff)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(datapack_align_ok_is((uint64_t)(uintptr_t)buff) != LDG_TRUTH_TRUE || datapack_align_ok_is(buff_size) != LDG_TRUTH_TRUE)) { return LDG_ERR_MEM_ALIGNMENT; }

    if (LDG_UNLIKELY(buff_size == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    return LDG_ERR_AOK;
}

uint32_t ldg_store_datapack_fmt(ldg_io_file_t *file, void *buff, uint64_t buff_size, uint64_t item_size, uint64_t cap, uint64_t entry_cap)
{
    ldg_store_datapack_hdr_t hdr = LDG_STRUCT_ZERO_INIT;
    ldg_store_datapack_entry_t entry = LDG_STRUCT_ZERO_INIT;
    uint64_t span = 0;
    uint64_t off = 0;
    uint64_t fill = 0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!file)) { return LDG_ERR_FUNC_ARG_NULL; }

    res = datapack_buff_ck(buff, buff_size);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    hdr.rev = LDG_STORE_DATAPACK_REV;
    hdr.align = LDG_STORE_DATAPACK_ALIGN;
    hdr.item_size = item_size;
    hdr.cap = cap;
    hdr.entry_cap = entry_cap;
    if (LDG_UNLIKELY(datapack_hdr_ok_is(&hdr) != LDG_TRUTH_TRUE)) { return LDG_ERR_FUNC_ARG_INVALID; }

    span = datapack_span_get(entry_cap * LDG_STORE_DATAPACK_ENTRY_SIZE);
    if (LDG_UNLIKELY(cap > UINT64_MAX - span - LDG_STORE_DATAPACK_ALIGN)) { return LDG_ERR_OVERFLOW; }

    res = ldg_io_file_truncate(file, LDG_STORE_DATAPACK_ALIGN + span + cap);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_mem_zero(buff, LDG_STORE_DATAPACK_ALIGN);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    entry.id = UINT64_MAX;
    for (fill = 0; fill < LDG_STORE_DATAPACK_ALIGN; fill += LDG_STORE_DATAPACK_ENTRY_SIZE) { datapack_entry_wr((uint8_t *)buff + fill, &entry); }

    for (off = LDG_STORE_DATAPACK_ALIGN; off < LDG_STORE_DATAPACK_ALIGN + span; off += LDG_STORE_DATAPACK_ALIGN)
    {
        res = datapack_blk_wr(file, off, buff, LDG_STORE_DATAPACK_ALIGN);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
    }

    res = datapack_hdr_wr(buff, &hdr);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = datapack_blk_wr(file, LDG_STORE_DATAPACK_HDR_OFF, buff, LDG_STORE_DATAPACK_ALIGN);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    return ldg_io_file_commit(file);
}

uint32_t ldg_store_datapack_hdr_get(ldg_io_file_t *file, void *buff, uint64_t buff_size, ldg_store_datapack_hdr_t *out)
{
    uint32_t res = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    res = ldg_mem_zero(out, sizeof(ldg_store_datapack_hdr_t));
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(!file)) { return LDG_ERR_FUNC_ARG_NULL; }

    res = datapack_buff_ck(buff, buff_size);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = datapack_blk_rd(file, LDG_STORE_DATAPACK_HDR_OFF, buff, LDG_STORE_DATAPACK_ALIGN);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    return datapack_hdr_rd(buff, out);
}

uint32_t ldg_store_datapack_pool_size_get(uint64_t entry_cap, uint64_t *out)
{
    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0;

    if (LDG_UNLIKELY(entry_cap == 0 || entry_cap > LDG_STORE_DATAPACK_ENTRY_CAP_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    *out = sizeof(ldg_store_datapack_t) + LDG_STORE_DATAPACK_ALIGN + LDG_STORE_DATAPACK_ALIGN + entry_cap * sizeof(ldg_store_datapack_entry_t);

    return LDG_ERR_AOK;
}

uint32_t ldg_store_datapack_create(ldg_mem_pool_t *pool, ldg_io_file_t *file, ldg_store_datapack_t **out)
{
    ldg_store_datapack_t *datapack = 0x0;
    void *mem = 0x0;
    uint32_t res = 0;
    uint8_t var = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0x0;

    if (LDG_UNLIKELY(!pool || !file)) { return LDG_ERR_FUNC_ARG_NULL; }

    var = ldg_mem_pool_var_is(pool);
    if (LDG_UNLIKELY(var == LDG_TRUTH_FALSE)) { return LDG_ERR_MEM_POOL_INVALID; }

    if (LDG_UNLIKELY(var != LDG_TRUTH_TRUE)) { return var; }

    res = ldg_mem_pool_alloc(pool, sizeof(ldg_store_datapack_t) + LDG_STORE_DATAPACK_ALIGN + LDG_STORE_DATAPACK_ALIGN, &mem);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    datapack = mem;
    datapack->file = file;
    datapack->buff = (uint8_t *)(uintptr_t)datapack_span_get((uint64_t)(uintptr_t)datapack + sizeof(ldg_store_datapack_t));

    res = datapack_blk_rd(file, LDG_STORE_DATAPACK_HDR_OFF, datapack->buff, LDG_STORE_DATAPACK_ALIGN);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = datapack_hdr_rd(datapack->buff, &datapack->hdr);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_mem_pool_alloc(pool, datapack->hdr.entry_cap * sizeof(ldg_store_datapack_entry_t), &mem);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    datapack->entry = mem;
    datapack->content_off = LDG_STORE_DATAPACK_ALIGN + datapack_span_get(datapack->hdr.entry_cap * LDG_STORE_DATAPACK_ENTRY_SIZE);
    datapack->slot_cunt = datapack->hdr.entry_cap;
    if (datapack->hdr.item_size != 0 && datapack->hdr.cap / datapack->hdr.item_size < datapack->slot_cunt) { datapack->slot_cunt = datapack->hdr.cap / datapack->hdr.item_size; }

    res = datapack_entry_span_rd(datapack);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    *out = datapack;

    return LDG_ERR_AOK;
}

uint32_t ldg_store_datapack_uncreate(ldg_store_datapack_t **datapack)
{
    if (LDG_UNLIKELY(!datapack || !*datapack)) { return LDG_ERR_FUNC_ARG_NULL; }

    (*datapack)->file = 0x0;
    *datapack = 0x0;

    return LDG_ERR_AOK;
}

uint32_t ldg_store_datapack_entry_add(ldg_store_datapack_t *datapack, uint64_t id, uint64_t size, uint64_t orig_size, uint32_t kind, uint32_t cksum, uint32_t orig_cksum)
{
    ldg_store_datapack_entry_t *entry = 0x0;
    uint64_t idx = 0;
    uint64_t span = 0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!datapack)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(id == UINT64_MAX || size == 0 || kind > LDG_STORE_DATAPACK_KIND_DEFLATE)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(kind == LDG_STORE_DATAPACK_KIND_RAW && (orig_size != size || orig_cksum != cksum))) { return LDG_ERR_FUNC_ARG_INVALID; }

    res = datapack_entry_find(datapack, id, &idx);
    if (LDG_UNLIKELY(res == LDG_ERR_AOK)) { return LDG_ERR_EXISTS; }

    if (datapack->hdr.item_size == 0)
    {
        if (LDG_UNLIKELY(datapack->hdr.entry_cunt >= datapack->hdr.entry_cap || size > datapack->hdr.cap - datapack->hdr.used)) { return LDG_ERR_FULL; }

        span = datapack_span_get(size);
        idx = datapack->hdr.entry_cunt;
        entry = &datapack->entry[idx];
        entry->off = datapack->hdr.used;
    }
    else
    {
        if (LDG_UNLIKELY(size > datapack->hdr.item_size)) { return LDG_ERR_FUNC_ARG_INVALID; }

        res = datapack_entry_find(datapack, UINT64_MAX, &idx);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return LDG_ERR_FULL; }

        span = datapack->hdr.item_size;
        entry = &datapack->entry[idx];
        entry->off = idx * datapack->hdr.item_size;
    }

    entry->id = id;
    entry->size = size;
    entry->orig_size = orig_size;
    entry->cksum = cksum;
    entry->orig_cksum = orig_cksum;
    entry->kind = kind;
    datapack->hdr.used += span;
    datapack->hdr.entry_cunt++;

    return LDG_ERR_AOK;
}

uint32_t ldg_store_datapack_entry_remove(ldg_store_datapack_t *datapack, uint64_t id)
{
    uint64_t idx = 0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!datapack)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(datapack->hdr.item_size == 0)) { return LDG_ERR_UNSUPPORTED; }

    if (LDG_UNLIKELY(id == UINT64_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    res = datapack_entry_find(datapack, id, &idx);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_mem_zero(&datapack->entry[idx], sizeof(ldg_store_datapack_entry_t));
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    datapack->entry[idx].id = UINT64_MAX;
    datapack->hdr.used -= datapack->hdr.item_size;
    datapack->hdr.entry_cunt--;

    return LDG_ERR_AOK;
}

uint32_t ldg_store_datapack_entry_info_get(const ldg_store_datapack_t *datapack, uint64_t id, ldg_store_datapack_entry_t *out)
{
    uint64_t idx = 0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    res = ldg_mem_zero(out, sizeof(ldg_store_datapack_entry_t));
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(!datapack)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(id == UINT64_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    res = datapack_entry_find(datapack, id, &idx);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    *out = datapack->entry[idx];

    return LDG_ERR_AOK;
}

uint32_t ldg_store_datapack_slot_get(const ldg_store_datapack_t *datapack, uint64_t slot, ldg_store_datapack_entry_t *out)
{
    uint64_t cunt = 0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    res = ldg_mem_zero(out, sizeof(ldg_store_datapack_entry_t));
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(!datapack)) { return LDG_ERR_FUNC_ARG_NULL; }

    cunt = datapack->slot_cunt;
    if (datapack->hdr.item_size == 0) { cunt = datapack->hdr.entry_cunt; }

    if (LDG_UNLIKELY(slot >= cunt)) { return LDG_ERR_BOUNDS; }

    if (datapack->entry[slot].id == UINT64_MAX) { return LDG_ERR_EMPTY; }

    *out = datapack->entry[slot];

    return LDG_ERR_AOK;
}

uint32_t ldg_store_datapack_entry_rd(ldg_store_datapack_t *datapack, uint64_t id, uint64_t off, void *dst, uint64_t len, uint64_t *out)
{
    const ldg_store_datapack_entry_t *entry = 0x0;
    uint64_t idx = 0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0;

    if (LDG_UNLIKELY(!datapack || !dst)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(id == UINT64_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    res = datapack_entry_find(datapack, id, &idx);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    entry = &datapack->entry[idx];

    res = datapack_span_ck(entry, off, dst, len);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = datapack_blk_rd(datapack->file, datapack->content_off + entry->off + off, dst, len);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    *out = len;
    if (entry->size - off < len) { *out = entry->size - off; }

    return LDG_ERR_AOK;
}

uint32_t ldg_store_datapack_entry_wr(ldg_store_datapack_t *datapack, uint64_t id, uint64_t off, const void *src, uint64_t len)
{
    const ldg_store_datapack_entry_t *entry = 0x0;
    uint64_t idx = 0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!datapack || !src)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(id == UINT64_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    res = datapack_entry_find(datapack, id, &idx);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    entry = &datapack->entry[idx];

    res = datapack_span_ck(entry, off, src, len);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    return datapack_blk_wr(datapack->file, datapack->content_off + entry->off + off, src, len);
}

uint32_t ldg_store_datapack_entry_verify(ldg_store_datapack_t *datapack, uint64_t id, void *buff, uint64_t buff_size)
{
    const ldg_store_datapack_entry_t *entry = 0x0;
    ldg_hash_fnv_t hash = LDG_STRUCT_ZERO_INIT;
    uint64_t idx = 0;
    uint64_t off = 0;
    uint64_t rest = 0;
    uint64_t chunk = 0;
    uint64_t portion = 0;
    uint32_t digest = 0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!datapack)) { return LDG_ERR_FUNC_ARG_NULL; }

    res = datapack_buff_ck(buff, buff_size);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(id == UINT64_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    res = datapack_entry_find(datapack, id, &idx);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    entry = &datapack->entry[idx];
    rest = entry->size;

    res = ldg_hash_fnv_init(&hash);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    while (rest > 0)
    {
        chunk = datapack_span_get(rest);
        if (chunk > buff_size) { chunk = buff_size; }

        portion = rest;
        if (portion > chunk) { portion = chunk; }

        res = datapack_blk_rd(datapack->file, datapack->content_off + entry->off + off, buff, chunk);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        res = ldg_hash_fnv_update(&hash, buff, portion);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        off += chunk;
        rest -= portion;
    }

    res = ldg_hash_fnv_digest_get(&hash, &digest);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(digest != entry->cksum)) { return LDG_ERR_INVALID; }

    return LDG_ERR_AOK;
}

uint32_t ldg_store_datapack_rst(ldg_store_datapack_t *datapack)
{
    uint64_t idx = 0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!datapack)) { return LDG_ERR_FUNC_ARG_NULL; }

    res = ldg_mem_zero(datapack->entry, datapack->hdr.entry_cap * sizeof(ldg_store_datapack_entry_t));
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    for (idx = 0; idx < datapack->hdr.entry_cap; idx++) { datapack->entry[idx].id = UINT64_MAX; }

    datapack->hdr.used = 0;
    datapack->hdr.entry_cunt = 0;

    return LDG_ERR_AOK;
}

uint32_t ldg_store_datapack_sync(ldg_store_datapack_t *datapack)
{
    uint32_t res = 0;

    if (LDG_UNLIKELY(!datapack)) { return LDG_ERR_FUNC_ARG_NULL; }

    res = datapack_entry_span_wr(datapack);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = datapack_hdr_wr(datapack->buff, &datapack->hdr);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = datapack_blk_wr(datapack->file, LDG_STORE_DATAPACK_HDR_OFF, datapack->buff, LDG_STORE_DATAPACK_ALIGN);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    return ldg_io_file_commit(datapack->file);
}

uint64_t ldg_store_datapack_used_get(const ldg_store_datapack_t *datapack)
{
    if (LDG_UNLIKELY(!datapack)) { return UINT64_MAX; }

    return datapack->hdr.used;
}

uint64_t ldg_store_datapack_remaining_get(const ldg_store_datapack_t *datapack)
{
    if (LDG_UNLIKELY(!datapack)) { return UINT64_MAX; }

    return datapack->hdr.cap - datapack->hdr.used;
}

uint64_t ldg_store_datapack_cap_get(const ldg_store_datapack_t *datapack)
{
    if (LDG_UNLIKELY(!datapack)) { return UINT64_MAX; }

    return datapack->hdr.cap;
}
