/**
 * @file freertos_shim.h
 * @brief FreeRTOS-style primitives with a host shim for unit testing.
 *
 * On target this header maps to real FreeRTOS (xQueueCreate/xQueueSend/
 * xQueueReceive, task watchdog via xTaskGetTickCount). For the host build
 * the same call shapes are backed by fixed-size queues and a cooperative
 * tick, so application logic compiles and tests unchanged.
 */
#ifndef FREERTOS_SHIM_H
#define FREERTOS_SHIM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef uint32_t TickType_t;
typedef enum { pdFALSE = 0, pdTRUE = 1 } BaseType_t;

/* --- Queue (fixed item size, fixed depth, no allocation) --- */
#define SHIM_QUEUE_MAX_DEPTH   (16U)
#define SHIM_QUEUE_ITEM_MAX    (32U)

typedef struct {
    uint8_t storage[SHIM_QUEUE_MAX_DEPTH][SHIM_QUEUE_ITEM_MAX];
    size_t  item_size;
    size_t  depth;
    size_t  head;
    size_t  tail;
    size_t  count;
} shim_queue_t;

typedef shim_queue_t *QueueHandle_t;

BaseType_t shim_queue_init(shim_queue_t *queue, size_t depth,
                           size_t item_size);
/** Non-blocking send/receive (timeout 0 semantics) for the host shim. */
BaseType_t xQueueSend(QueueHandle_t queue, const void *item);
BaseType_t xQueueReceive(QueueHandle_t queue, void *out_item);
size_t     uxQueueMessagesWaiting(QueueHandle_t queue);

/* --- Software watchdog: each task must kick within its budget --- */
#define WATCHDOG_MAX_TASKS (8U)

typedef struct {
    const char *name;
    TickType_t  budget_ticks;
    TickType_t  last_kick;
    bool        registered;
    bool        expired;
} watchdog_entry_t;

typedef struct {
    watchdog_entry_t entries[WATCHDOG_MAX_TASKS];
    size_t           count;
} watchdog_t;

void watchdog_init(watchdog_t *wd);
int  watchdog_register(watchdog_t *wd, const char *name,
                       TickType_t budget_ticks, TickType_t now);
void watchdog_kick(watchdog_t *wd, int task_id, TickType_t now);
/** Returns number of tasks whose budget has expired at tick `now`. */
size_t watchdog_check(watchdog_t *wd, TickType_t now);

#endif /* FREERTOS_SHIM_H */
