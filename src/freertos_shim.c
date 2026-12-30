#include "freertos_shim.h"

#include <string.h>

BaseType_t shim_queue_init(shim_queue_t *queue, size_t depth,
                           size_t item_size)
{
    BaseType_t result = pdFALSE;

    if ((queue != NULL) && (depth > 0U) &&
        (depth <= SHIM_QUEUE_MAX_DEPTH) && (item_size > 0U) &&
        (item_size <= SHIM_QUEUE_ITEM_MAX)) {
        (void)memset(queue, 0, sizeof(*queue));
        queue->depth = depth;
        queue->item_size = item_size;
        result = pdTRUE;
    }
    return result;
}

BaseType_t xQueueSend(QueueHandle_t queue, const void *item)
{
    BaseType_t result = pdFALSE;

    if ((queue != NULL) && (item != NULL) &&
        (queue->count < queue->depth)) {
        (void)memcpy(queue->storage[queue->head], item, queue->item_size);
        queue->head = (queue->head + 1U) % queue->depth;
        queue->count++;
        result = pdTRUE;
    }
    return result;
}

BaseType_t xQueueReceive(QueueHandle_t queue, void *out_item)
{
    BaseType_t result = pdFALSE;

    if ((queue != NULL) && (out_item != NULL) && (queue->count > 0U)) {
        (void)memcpy(out_item, queue->storage[queue->tail],
                     queue->item_size);
        queue->tail = (queue->tail + 1U) % queue->depth;
        queue->count--;
        result = pdTRUE;
    }
    return result;
}

size_t uxQueueMessagesWaiting(QueueHandle_t queue)
{
    return (queue != NULL) ? queue->count : 0U;
}

void watchdog_init(watchdog_t *wd)
{
    if (wd != NULL) {
        (void)memset(wd, 0, sizeof(*wd));
    }
}

int watchdog_register(watchdog_t *wd, const char *name,
                      TickType_t budget_ticks, TickType_t now)
{
    int task_id = -1;

    if ((wd != NULL) && (name != NULL) &&
        (wd->count < WATCHDOG_MAX_TASKS)) {
        watchdog_entry_t *entry = &wd->entries[wd->count];
        entry->name = name;
        entry->budget_ticks = budget_ticks;
        entry->last_kick = now;
        entry->registered = true;
        entry->expired = false;
        task_id = (int)wd->count;
        wd->count++;
    }
    return task_id;
}

void watchdog_kick(watchdog_t *wd, int task_id, TickType_t now)
{
    if ((wd != NULL) && (task_id >= 0) &&
        ((size_t)task_id < wd->count)) {
        wd->entries[task_id].last_kick = now;
        wd->entries[task_id].expired = false;
    }
}

size_t watchdog_check(watchdog_t *wd, TickType_t now)
{
    size_t expired = 0U;
    size_t i = 0U;

    if (wd != NULL) {
        for (i = 0U; i < wd->count; i++) {
            watchdog_entry_t *entry = &wd->entries[i];
            if (entry->registered &&
                ((now - entry->last_kick) > entry->budget_ticks)) {
                entry->expired = true;
                expired++;
            }
        }
    }
    return expired;
}
