
#pragma once

/* Sensor service: BMP280 context, state and public API. */

#include "bmp280.h"
#include <stdbool.h>

/* Service context combining driver state and validation controls. */
typedef struct
{
    bmp280_t bmp;        // BMP280 driver context
    bool ready;          // True after successful initialization
    bool inject_timeout; // Simulate timeout during validation
} sensor_service_t;

/* Initialize the service and underlying BMP280 driver. */
esp_err_t sensor_service_init(sensor_service_t *s);

/* Read validated temperature (0.01 °C) and pressure (Pa). */
esp_err_t sensor_service_read(
    sensor_service_t *s,
    int32_t *temp_cdeg,
    uint32_t *pressure_pa);
