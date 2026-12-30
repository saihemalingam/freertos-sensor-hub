#include "mock_hal.h"

#include <string.h>

#include "sensors.h"

static hal_status_t mock_i2c_write_read(void *ctx, uint8_t addr7,
                                        const uint8_t *write_data,
                                        size_t write_len,
                                        uint8_t *read_data, size_t read_len)
{
    mock_i2c_device_t *dev = (mock_i2c_device_t *)ctx;
    hal_status_t status = HAL_OK;

    if ((dev == NULL) || (write_data == NULL) || (read_data == NULL)) {
        status = HAL_ERR_NULL;
    } else if ((!dev->present) || (addr7 != dev->addr7)) {
        status = HAL_ERR_NACK;
    } else if ((write_len < 1U) || (write_data[0] != TEMP_SENSOR_REG_TEMP)) {
        status = HAL_ERR_BUS;
    } else {
        dev->transactions++;
        if (read_len >= 2U) {
            read_data[0] = dev->temp_reg[0];
            read_data[1] = dev->temp_reg[1];
        }
    }
    return status;
}

static hal_status_t mock_i2c_write(void *ctx, uint8_t addr7,
                                   const uint8_t *data, size_t length)
{
    mock_i2c_device_t *dev = (mock_i2c_device_t *)ctx;
    hal_status_t status = HAL_OK;

    if ((dev == NULL) || (data == NULL) || (length == 0U)) {
        status = HAL_ERR_NULL;
    } else if ((!dev->present) || (addr7 != dev->addr7)) {
        status = HAL_ERR_NACK;
    } else {
        dev->transactions++;
    }
    return status;
}

void mock_i2c_init(mock_i2c_device_t *dev, uint8_t addr7)
{
    if (dev != NULL) {
        (void)memset(dev, 0, sizeof(*dev));
        dev->addr7 = addr7;
        dev->present = true;
    }
}

void mock_i2c_set_temperature_millic(mock_i2c_device_t *dev, int32_t millic)
{
    int32_t counts = 0;
    uint16_t raw = 0U;

    if (dev != NULL) {
        /* Inverse of driver math: counts = millic * 10 / 625. */
        counts = (millic * 10) / 625;
        raw = (uint16_t)((uint16_t)(counts & 0x0FFF) << 4U);
        dev->temp_reg[0] = (uint8_t)(raw >> 8U);
        dev->temp_reg[1] = (uint8_t)(raw & 0xFFU);
    }
}

hal_i2c_t mock_i2c_bus(mock_i2c_device_t *dev)
{
    hal_i2c_t bus;
    bus.ctx = dev;
    bus.write_read = mock_i2c_write_read;
    bus.write = mock_i2c_write;
    return bus;
}

static hal_status_t mock_spi_transfer(void *ctx, const uint8_t *tx,
                                      uint8_t *rx, size_t length)
{
    mock_spi_device_t *dev = (mock_spi_device_t *)ctx;
    hal_status_t status = HAL_OK;

    if ((dev == NULL) || (tx == NULL) || (rx == NULL)) {
        status = HAL_ERR_NULL;
    } else if (!dev->present) {
        status = HAL_ERR_BUS;
    } else if ((length < 3U) || (tx[0] != PRESSURE_CMD_READ)) {
        status = HAL_ERR_BUS;
    } else {
        dev->transactions++;
        rx[0] = 0x00U;
        rx[1] = (uint8_t)(dev->pressure_raw >> 8U);
        rx[2] = (uint8_t)(dev->pressure_raw & 0xFFU);
    }
    return status;
}

void mock_spi_init(mock_spi_device_t *dev, uint16_t pressure_raw)
{
    if (dev != NULL) {
        (void)memset(dev, 0, sizeof(*dev));
        dev->pressure_raw = pressure_raw;
        dev->present = true;
    }
}

hal_spi_t mock_spi_bus(mock_spi_device_t *dev)
{
    hal_spi_t bus;
    bus.ctx = dev;
    bus.transfer = mock_spi_transfer;
    return bus;
}
