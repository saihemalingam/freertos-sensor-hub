/**
 * @file sensor_hub.h
 * @brief Sensor-hub application: acquisition -> queue -> filter -> telemetry.
 *
 * Task model (FreeRTOS on target, cooperative tick on host):
 *   AcquisitionTask  reads I2C temperature + SPI pressure, posts samples
 *   ProcessingTask   drains the queue, moving-average filter, range checks
 *   TelemetryTask    packs processed frames into a ring buffer (UART TX)
 * Each task kicks the software watchdog; a stalled task is detectable via
 * watchdog_check().
 */
#ifndef SENSOR_HUB_H
#define SENSOR_HUB_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "freertos_shim.h"
#include "hal.h"
#include "ring_buffer.h"

#define SENSOR_HUB_QUEUE_DEPTH   (8U)
#define SENSOR_HUB_FILTER_WINDOW (4U)
#define SENSOR_HUB_TEMP_MIN_MC   (-40000)
#define SENSOR_HUB_TEMP_MAX_MC   (125000)

typedef struct {
    TickType_t tick;
    int32_t    temperature_millic;
    int32_t    pressure_pa;
    bool       temp_valid;
    bool       pressure_valid;
} sensor_sample_t;

typedef struct {
    hal_i2c_t      i2c;
    hal_spi_t      spi;
    shim_queue_t   sample_queue;
    ring_buffer_t  telemetry;        /* packed frames awaiting UART TX */
    watchdog_t     watchdog;
    int            wd_acquisition;
    int            wd_processing;
    TickType_t     tick;

    /* Processing state */
    int32_t        temp_window[SENSOR_HUB_FILTER_WINDOW];
    size_t         window_count;
    size_t         window_index;
    int32_t        filtered_temp_millic;
    uint32_t       samples_processed;
    uint32_t       samples_dropped;  /* queue full or invalid */
    uint32_t       range_faults;
} sensor_hub_t;

bool sensor_hub_init(sensor_hub_t *hub, hal_i2c_t i2c, hal_spi_t spi);

/** One cooperative tick: runs each "task" once. */
void sensor_hub_tick(sensor_hub_t *hub);

/* Individual task steps (also called by sensor_hub_tick). */
void sensor_hub_acquisition_step(sensor_hub_t *hub);
void sensor_hub_processing_step(sensor_hub_t *hub);

#endif /* SENSOR_HUB_H */
