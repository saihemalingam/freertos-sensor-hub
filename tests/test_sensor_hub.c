/* Host unit tests: ring buffer, queue, watchdog, drivers, hub pipeline. */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "freertos_shim.h"
#include "mock_hal.h"
#include "ring_buffer.h"
#include "sensor_hub.h"
#include "sensors.h"

static int g_checks = 0;
#define CHECK(cond) do { g_checks++; assert(cond); } while (0)

static void test_ring_buffer(void)
{
    ring_buffer_t rb;
    uint8_t byte = 0U;
    size_t i = 0U;

    ring_buffer_init(&rb);
    CHECK(ring_buffer_is_empty(&rb));
    CHECK(!ring_buffer_pop(&rb, &byte));

    for (i = 0U; i < RING_BUFFER_CAPACITY; i++) {
        CHECK(ring_buffer_push(&rb, (uint8_t)i));
    }
    CHECK(ring_buffer_is_full(&rb));
    CHECK(!ring_buffer_push(&rb, 0xFFU));  /* full: rejected, not overwritten */

    for (i = 0U; i < RING_BUFFER_CAPACITY; i++) {
        CHECK(ring_buffer_pop(&rb, &byte));
        CHECK(byte == (uint8_t)i);
    }
    CHECK(ring_buffer_is_empty(&rb));

    /* Wrap-around keeps FIFO order. */
    CHECK(ring_buffer_push(&rb, 1U));
    CHECK(ring_buffer_push(&rb, 2U));
    CHECK(ring_buffer_pop(&rb, &byte) && byte == 1U);
    CHECK(ring_buffer_push(&rb, 3U));
    CHECK(ring_buffer_pop(&rb, &byte) && byte == 2U);
    CHECK(ring_buffer_pop(&rb, &byte) && byte == 3U);
}

static void test_queue(void)
{
    shim_queue_t queue;
    sensor_sample_t in;
    sensor_sample_t out;
    int i = 0;

    CHECK(shim_queue_init(&queue, 2U, sizeof(sensor_sample_t)) == pdTRUE);
    (void)memset(&in, 0, sizeof(in));

    for (i = 0; i < 2; i++) {
        in.tick = (TickType_t)i;
        CHECK(xQueueSend(&queue, &in) == pdTRUE);
    }
    in.tick = 99U;
    CHECK(xQueueSend(&queue, &in) == pdFALSE);  /* full */
    CHECK(uxQueueMessagesWaiting(&queue) == 2U);

    CHECK(xQueueReceive(&queue, &out) == pdTRUE && out.tick == 0U);
    CHECK(xQueueReceive(&queue, &out) == pdTRUE && out.tick == 1U);
    CHECK(xQueueReceive(&queue, &out) == pdFALSE);  /* empty */
}

static void test_watchdog(void)
{
    watchdog_t wd;
    int task_a = -1;
    int task_b = -1;

    watchdog_init(&wd);
    task_a = watchdog_register(&wd, "A", 10U, 0U);
    task_b = watchdog_register(&wd, "B", 10U, 0U);
    CHECK(task_a >= 0 && task_b >= 0);

    watchdog_kick(&wd, task_a, 8U);
    /* At tick 15: A kicked at 8 (7 ago, ok), B at 0 (15 ago, expired). */
    CHECK(watchdog_check(&wd, 15U) == 1U);
    CHECK(!wd.entries[task_a].expired);
    CHECK(wd.entries[task_b].expired);

    watchdog_kick(&wd, task_b, 15U);
    CHECK(watchdog_check(&wd, 16U) == 0U);
}

static void test_sensor_drivers(void)
{
    mock_i2c_device_t i2c_dev;
    mock_spi_device_t spi_dev;
    hal_i2c_t i2c;
    hal_spi_t spi;
    int32_t millic = 0;
    int32_t pa = 0;

    mock_i2c_init(&i2c_dev, TEMP_SENSOR_I2C_ADDR);
    mock_i2c_set_temperature_millic(&i2c_dev, 25000);
    i2c = mock_i2c_bus(&i2c_dev);
    CHECK(temp_sensor_read_millic(&i2c, &millic) == HAL_OK);
    CHECK(millic == 25000);

    mock_i2c_set_temperature_millic(&i2c_dev, -10000);
    CHECK(temp_sensor_read_millic(&i2c, &millic) == HAL_OK);
    CHECK(millic == -10000);

    i2c_dev.present = false;  /* device removed -> NACK */
    CHECK(temp_sensor_read_millic(&i2c, &millic) == HAL_ERR_NACK);

    mock_spi_init(&spi_dev, 32768U);
    spi = mock_spi_bus(&spi_dev);
    CHECK(pressure_sensor_read_pa(&spi, &pa) == HAL_OK);
    CHECK(pa == 70000);

    spi_dev.pressure_raw = 0U;
    CHECK(pressure_sensor_read_pa(&spi, &pa) == HAL_OK && pa == 30000);
    spi_dev.pressure_raw = 65535U;
    CHECK(pressure_sensor_read_pa(&spi, &pa) == HAL_OK && pa == 110000);
}

static void test_hub_pipeline(void)
{
    mock_i2c_device_t i2c_dev;
    mock_spi_device_t spi_dev;
    sensor_hub_t hub;
    int i = 0;
    uint8_t byte = 0U;

    mock_i2c_init(&i2c_dev, TEMP_SENSOR_I2C_ADDR);
    mock_i2c_set_temperature_millic(&i2c_dev, 20000);
    mock_spi_init(&spi_dev, 32768U);

    CHECK(sensor_hub_init(&hub, mock_i2c_bus(&i2c_dev),
                          mock_spi_bus(&spi_dev)));

    for (i = 0; i < 4; i++) {
        sensor_hub_tick(&hub);
    }
    CHECK(hub.samples_processed == 4U);
    CHECK(hub.samples_dropped == 0U);
    CHECK(hub.filtered_temp_millic == 20000);
    CHECK(ring_buffer_count(&hub.telemetry) == 40U);  /* 4 frames x 10 B */

    /* First telemetry frame: AA <20000 BE> <70000 BE> 55 */
    CHECK(ring_buffer_pop(&hub.telemetry, &byte) && byte == 0xAAU);
    CHECK(ring_buffer_pop(&hub.telemetry, &byte) && byte == 0x00U);
    CHECK(ring_buffer_pop(&hub.telemetry, &byte) && byte == 0x00U);
    CHECK(ring_buffer_pop(&hub.telemetry, &byte) && byte == 0x4EU);
    CHECK(ring_buffer_pop(&hub.telemetry, &byte) && byte == 0x20U);

    /* Step change: filter averages old + new window. */
    mock_i2c_set_temperature_millic(&i2c_dev, 24000);
    sensor_hub_tick(&hub);
    /* window now holds 20,20,20,24 (k) -> 21k */
    CHECK(hub.filtered_temp_millic == 21000);

    /* Sensor disappears: sample dropped, watchdog still kicked. */
    i2c_dev.present = false;
    sensor_hub_tick(&hub);
    CHECK(hub.samples_dropped == 1U);
    CHECK(watchdog_check(&hub.watchdog, hub.tick) == 0U);

    /* Stalled processing task is caught by the watchdog. */
    i2c_dev.present = true;
    for (i = 0; i < 15; i++) {
        hub.tick++;
        sensor_hub_acquisition_step(&hub);  /* processing never runs */
    }
    CHECK(watchdog_check(&hub.watchdog, hub.tick) >= 1U);
    CHECK(hub.watchdog.entries[hub.wd_processing].expired);
    CHECK(!hub.watchdog.entries[hub.wd_acquisition].expired);
}

int main(void)
{
    test_ring_buffer();
    test_queue();
    test_watchdog();
    test_sensor_drivers();
    test_hub_pipeline();
    (void)printf("freertos-sensor-hub: all %d checks passed\n", g_checks);
    return 0;
}
