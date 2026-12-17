
#pragma once

#include "esp_err.h"
#include <stdint.h>

/* BMP280 device context: calibration, compensation and I2C address. */
typedef struct
{
    uint16_t t1;
    int16_t t2, t3;

    uint16_t p1;
    int16_t p2, p3, p4, p5, p6, p7, p8, p9;

    int32_t t_fine; // Intermediate temperature compensation value
    uint8_t addr;   // Detected I2C device address (0x76 or 0x77)
} bmp280_t;

/* Configure I2C, detect BMP280 and load calibration data. */
esp_err_t bmp280_init(bmp280_t *dev);

/* Read compensated temperature (0.01 °C) and pressure (Pa). */
esp_err_t bmp280_read(
    bmp280_t *dev,
    int32_t *temp_cdeg,
    uint32_t *pressure_pa);
