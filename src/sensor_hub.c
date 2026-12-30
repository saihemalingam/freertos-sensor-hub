#include "sensor_hub.h"

#include <string.h>

#include "sensors.h"

#define WD_BUDGET_TICKS (10U)

bool sensor_hub_init(sensor_hub_t *hub, hal_i2c_t i2c, hal_spi_t spi)
{
    bool ok = false;

    if (hub != NULL) {
        (void)memset(hub, 0, sizeof(*hub));
        hub->i2c = i2c;
        hub->spi = spi;
        ring_buffer_init(&hub->telemetry);
        watchdog_init(&hub->watchdog);
        hub->wd_acquisition = watchdog_register(&hub->watchdog,
                                                "Acquisition",
                                                WD_BUDGET_TICKS, 0U);
        hub->wd_processing = watchdog_register(&hub->watchdog,
                                               "Processing",
                                               WD_BUDGET_TICKS, 0U);
        ok = (shim_queue_init(&hub->sample_queue, SENSOR_HUB_QUEUE_DEPTH,
                              sizeof(sensor_sample_t)) == pdTRUE) &&
             (hub->wd_acquisition >= 0) && (hub->wd_processing >= 0);
    }
    return ok;
}

void sensor_hub_acquisition_step(sensor_hub_t *hub)
{
    sensor_sample_t sample;

    if (hub != NULL) {
        (void)memset(&sample, 0, sizeof(sample));
        sample.tick = hub->tick;
        sample.temp_valid =
            (temp_sensor_read_millic(&hub->i2c,
                                     &sample.temperature_millic) == HAL_OK);
        sample.pressure_valid =
            (pressure_sensor_read_pa(&hub->spi,
                                     &sample.pressure_pa) == HAL_OK);

        if (xQueueSend(&hub->sample_queue, &sample) != pdTRUE) {
            hub->samples_dropped++;  /* queue full: newest sample lost */
        }
        watchdog_kick(&hub->watchdog, hub->wd_acquisition, hub->tick);
    }
}

static void telemetry_pack(sensor_hub_t *hub, const sensor_sample_t *sample)
{
    /* Frame: [0xAA][temp_millic int32 BE][pressure_pa int32 BE][0x55] */
    uint8_t frame[10];
    uint32_t temp = (uint32_t)hub->filtered_temp_millic;
    uint32_t pressure = (uint32_t)sample->pressure_pa;
    size_t i = 0U;

    frame[0] = 0xAAU;
    frame[1] = (uint8_t)(temp >> 24U);
    frame[2] = (uint8_t)(temp >> 16U);
    frame[3] = (uint8_t)(temp >> 8U);
    frame[4] = (uint8_t)(temp);
    frame[5] = (uint8_t)(pressure >> 24U);
    frame[6] = (uint8_t)(pressure >> 16U);
    frame[7] = (uint8_t)(pressure >> 8U);
    frame[8] = (uint8_t)(pressure);
    frame[9] = 0x55U;

    for (i = 0U; i < sizeof(frame); i++) {
        (void)ring_buffer_push(&hub->telemetry, frame[i]);
    }
}

void sensor_hub_processing_step(sensor_hub_t *hub)
{
    sensor_sample_t sample;

    if (hub != NULL) {
        while (xQueueReceive(&hub->sample_queue, &sample) == pdTRUE) {
            if (!sample.temp_valid) {
                hub->samples_dropped++;
                continue;
            }
            if ((sample.temperature_millic < SENSOR_HUB_TEMP_MIN_MC) ||
                (sample.temperature_millic > SENSOR_HUB_TEMP_MAX_MC)) {
                hub->range_faults++;
                continue;
            }

            hub->temp_window[hub->window_index] =
                sample.temperature_millic;
            hub->window_index =
                (hub->window_index + 1U) % SENSOR_HUB_FILTER_WINDOW;
            if (hub->window_count < SENSOR_HUB_FILTER_WINDOW) {
                hub->window_count++;
            }

            {
                int32_t sum = 0;
                size_t i = 0U;
                for (i = 0U; i < hub->window_count; i++) {
                    sum += hub->temp_window[i];
                }
                hub->filtered_temp_millic =
                    sum / (int32_t)hub->window_count;
            }

            hub->samples_processed++;
            telemetry_pack(hub, &sample);
        }
        watchdog_kick(&hub->watchdog, hub->wd_processing, hub->tick);
    }
}

void sensor_hub_tick(sensor_hub_t *hub)
{
    if (hub != NULL) {
        hub->tick++;
        sensor_hub_acquisition_step(hub);
        sensor_hub_processing_step(hub);
    }
}
