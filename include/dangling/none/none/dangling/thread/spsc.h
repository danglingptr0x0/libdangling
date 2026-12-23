#ifndef LDG_THREAD_SPSC_H
#define LDG_THREAD_SPSC_H

#include <stdint.h>
#include <dangling/core/macros.h>

typedef struct ldg_spsc_queue
{
    uint8_t *buff;
    uint64_t buff_size;
    uint64_t item_size;
    uint64_t cap;
    uint64_t hd;
    uint8_t pudding0[LDG_AMD64_CACHE_LN_WIDTH - sizeof(uint8_t *) - sizeof(uint64_t) - sizeof(uint64_t) - sizeof(uint64_t) - sizeof(uint64_t)];
    uint64_t tail;
    uint8_t pudding1[LDG_AMD64_CACHE_LN_WIDTH - sizeof(uint64_t)];
} LDG_ALIGNED ldg_spsc_queue_t;

LDG_EXPORT uint32_t ldg_spsc_init(ldg_spsc_queue_t *queue, uint64_t item_size, uint64_t cap);
LDG_EXPORT uint32_t ldg_spsc_shutdown(ldg_spsc_queue_t *queue);
LDG_EXPORT uint32_t ldg_spsc_push(ldg_spsc_queue_t *queue, const void *item);
LDG_EXPORT uint32_t ldg_spsc_pop(ldg_spsc_queue_t *queue, void *item_out);
LDG_EXPORT uint32_t ldg_spsc_peek(ldg_spsc_queue_t *queue, void *item_out);
LDG_EXPORT uint64_t ldg_spsc_cunt_get(const ldg_spsc_queue_t *queue);
LDG_EXPORT uint8_t ldg_spsc_empty_is(const ldg_spsc_queue_t *queue);
LDG_EXPORT uint8_t ldg_spsc_full_is(const ldg_spsc_queue_t *queue);

#endif
