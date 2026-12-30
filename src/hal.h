/**
 * @file hal.h
 * @brief Hardware abstraction for I2C / SPI buses.
 *
 * Drivers depend only on these function-pointer interfaces, so on target
 * they bind to STM32/NXP/etc. peripheral drivers and on the host they bind
 * to the mock devices in mock_hal.h — the driver code is identical.
 */
#ifndef HAL_H
#define HAL_H

#include <stddef.h>
#include <stdint.h>

typedef enum {
    HAL_OK = 0,
    HAL_ERR_NULL,
    HAL_ERR_NACK,      /* I2C slave did not acknowledge */
    HAL_ERR_TIMEOUT,
    HAL_ERR_BUS
} hal_status_t;

typedef struct {
    void *ctx;
    /** Write then repeated-start read (typical register access). */
    hal_status_t (*write_read)(void *ctx, uint8_t addr7,
                               const uint8_t *write_data, size_t write_len,
                               uint8_t *read_data, size_t read_len);
    hal_status_t (*write)(void *ctx, uint8_t addr7,
                          const uint8_t *data, size_t length);
} hal_i2c_t;

typedef struct {
    void *ctx;
    /** Full-duplex transfer with chip-select handled by the HAL. */
    hal_status_t (*transfer)(void *ctx, const uint8_t *tx, uint8_t *rx,
                             size_t length);
} hal_spi_t;

#endif /* HAL_H */
