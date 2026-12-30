/**
 * @file mock_hal.h
 * @brief Host mock I2C/SPI devices for unit testing the sensor drivers.
 *
 * The mocks emulate register-level behavior: the I2C mock serves a
 * programmable temperature register and NACKs unknown addresses; the SPI
 * mock answers the read-pressure command with a programmable raw count.
 */
#ifndef MOCK_HAL_H
#define MOCK_HAL_H

#include <stdbool.h>
#include <stdint.h>

#include "hal.h"

typedef struct {
    uint8_t addr7;
    uint8_t temp_reg[2];   /* raw register bytes served on read */
    bool    present;       /* false -> every access NACKs */
    unsigned transactions;
} mock_i2c_device_t;

void      mock_i2c_init(mock_i2c_device_t *dev, uint8_t addr7);
/** Program the mock to report a temperature in milli-degrees C. */
void      mock_i2c_set_temperature_millic(mock_i2c_device_t *dev,
                                          int32_t millic);
hal_i2c_t mock_i2c_bus(mock_i2c_device_t *dev);

typedef struct {
    uint16_t pressure_raw;
    bool     present;      /* false -> bus error */
    unsigned transactions;
} mock_spi_device_t;

void      mock_spi_init(mock_spi_device_t *dev, uint16_t pressure_raw);
hal_spi_t mock_spi_bus(mock_spi_device_t *dev);

#endif /* MOCK_HAL_H */
