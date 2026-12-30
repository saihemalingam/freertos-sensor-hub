#include "sensors.h"

hal_status_t temp_sensor_read_millic(const hal_i2c_t *bus,
                                     int32_t *out_millic)
{
    hal_status_t status = HAL_OK;
    uint8_t reg = TEMP_SENSOR_REG_TEMP;
    uint8_t raw[2] = {0U, 0U};
    int16_t counts = 0;

    if ((bus == NULL) || (bus->write_read == NULL) || (out_millic == NULL)) {
        status = HAL_ERR_NULL;
    } else {
        status = bus->write_read(bus->ctx, TEMP_SENSOR_I2C_ADDR,
                                 &reg, 1U, raw, sizeof(raw));
        if (status == HAL_OK) {
            /* 12-bit two's-complement, left-justified; 0.0625 C per LSB. */
            counts = (int16_t)(((uint16_t)raw[0] << 8U) | raw[1]);
            counts = (int16_t)(counts >> 4);
            *out_millic = (int32_t)counts * 625 / 10;
        }
    }
    return status;
}

hal_status_t pressure_sensor_read_pa(const hal_spi_t *bus, int32_t *out_pa)
{
    hal_status_t status = HAL_OK;
    uint8_t tx[3] = {PRESSURE_CMD_READ, 0x00U, 0x00U};
    uint8_t rx[3] = {0U, 0U, 0U};
    uint32_t raw = 0U;

    if ((bus == NULL) || (bus->transfer == NULL) || (out_pa == NULL)) {
        status = HAL_ERR_NULL;
    } else {
        status = bus->transfer(bus->ctx, tx, rx, sizeof(tx));
        if (status == HAL_OK) {
            raw = ((uint32_t)rx[1] << 8U) | rx[2];
            /* Linear map 0..65535 -> 30000..110000 Pa (integer math). */
            *out_pa = 30000 + (int32_t)((raw * 80000UL) / 65535UL);
        }
    }
    return status;
}
