#ifndef LDG_THREAD_POOL_H
#define LDG_THREAD_POOL_H

#include <stdint.h>
#include <dangling/core/macros.h>
#include <dangling/thread/mpmc.h>

#define LDG_THREAD_POOL_MAX_WORKERS 64
#define LDG_THREAD_POOL_TASK_QUEUE_CAP 1024
#define LDG_THREAD_POOL_WAIT_TIMEOUT_MS 10

typedef uint32_t (*ldg_thread_pool_worker_func_t)(uint32_t worker_id, void *arg);

typedef struct ldg_thread_pool_task
{
    ldg_thread_pool_worker_func_t func;
    void *arg;
} ldg_thread_pool_task_t;

typedef enum ldg_thread_pool_worker_state
{
    LDG_THREAD_POOL_WORKER_IDLE = 0,
    LDG_THREAD_POOL_WORKER_STARTING,
    LDG_THREAD_POOL_WORKER_RUNNING,
    LDG_THREAD_POOL_WORKER_STOPPED
} ldg_thread_pool_worker_state_t;

typedef enum ldg_thread_pool_affinity
{
    LDG_THREAD_POOL_AFFINITY_NONE = 0,
    LDG_THREAD_POOL_AFFINITY_SPREAD,
    LDG_THREAD_POOL_AFFINITY_MASK
} ldg_thread_pool_affinity_t;

typedef enum ldg_thread_pool_priority
{
    LDG_THREAD_POOL_PRIORITY_NONE = 0,
    LDG_THREAD_POOL_PRIORITY_IDLE,
    LDG_THREAD_POOL_PRIORITY_LOW,
    LDG_THREAD_POOL_PRIORITY_NORMAL,
    LDG_THREAD_POOL_PRIORITY_HIGH,
    LDG_THREAD_POOL_PRIORITY_REALTIME
} ldg_thread_pool_priority_t;

typedef struct ldg_thread_pool_worker
{
    uint64_t handle;
    ldg_thread_pool_worker_func_t func;
    void *func_argument;
    void *pool;
    uint32_t id;
    uint32_t core_id;
    volatile uint8_t state;
    volatile uint8_t should_stop;
    uint8_t pudding[22];
} LDG_ALIGNED ldg_thread_pool_worker_t;

typedef struct ldg_thread_pool
{
    ldg_thread_pool_worker_t workers[LDG_THREAD_POOL_MAX_WORKERS];
    ldg_mpmc_queue_t *task_queue;
    uint64_t affinity_mask;
    uint32_t affinity;
    uint32_t worker_cunt;
    uint32_t priority;
    volatile uint8_t is_running;
    uint8_t is_init;
    volatile uint8_t is_custom;
    volatile uint8_t is_stopping;
    uint8_t pudding[32];
} LDG_ALIGNED ldg_thread_pool_t;

LDG_EXPORT uint32_t ldg_thread_pool_init(ldg_thread_pool_t *pool, uint32_t worker_cunt);
LDG_EXPORT uint32_t ldg_thread_pool_shutdown(ldg_thread_pool_t *pool);
LDG_EXPORT uint32_t ldg_thread_pool_start(ldg_thread_pool_t *pool, ldg_thread_pool_worker_func_t func, void *arg);
LDG_EXPORT uint32_t ldg_thread_pool_stop(ldg_thread_pool_t *pool);
LDG_EXPORT uint64_t ldg_thread_pool_worker_cunt_get(ldg_thread_pool_t *pool);
LDG_EXPORT uint32_t ldg_thread_pool_submit(ldg_thread_pool_t *pool, ldg_thread_pool_worker_func_t func, void *arg);
LDG_EXPORT uint32_t ldg_thread_pool_task_run(ldg_thread_pool_t *pool, uint32_t worker_id);
LDG_EXPORT uint32_t ldg_thread_pool_affinity_set(ldg_thread_pool_t *pool, ldg_thread_pool_affinity_t policy, uint64_t mask);
LDG_EXPORT uint32_t ldg_thread_pool_priority_set(ldg_thread_pool_t *pool, ldg_thread_pool_priority_t lvl);

#endif
