/**
 * @file sensors.h
 * @brief I2C temperature sensor + SPI pressure sensor drivers.
 *
 * Register maps are modeled on common parts (TMP102-style I2C temperature
 * sensor; BMP280-style SPI pressure readout simplified to a 16-bit raw
 * value). Conversion math is integer-only, as on a small MCU without FPU
 * assumptions.
 */
#ifndef SENSORS_H
#define SENSORS_H

#include <stdint.h>

#include "hal.h"

/* --- I2C temperature sensor (TMP102-style) --- */
#define TEMP_SENSOR_I2C_ADDR   (0x48U)
#define TEMP_SENSOR_REG_TEMP   (0x00U)
#define TEMP_SENSOR_REG_CONFIG (0x01U)

/** Read temperature in milli-degrees Celsius (e.g. 25375 = 25.375 C). */
hal_status_t temp_sensor_read_millic(const hal_i2c_t *bus,
                                     int32_t *out_millic);

/* --- SPI pressure sensor --- */
#define PRESSURE_CMD_READ      (0xF7U)  /* read-pressure command byte */

/** Read pressure in pascals from a 16-bit raw count (0..65535 -> 30000..110000 Pa). */
hal_status_t pressure_sensor_read_pa(const hal_spi_t *bus, int32_t *out_pa);

#endif /* SENSORS_H */
