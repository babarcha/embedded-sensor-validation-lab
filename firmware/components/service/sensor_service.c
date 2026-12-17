
/*
 * Sensor service: initialization, fault injection and
 * validated temperature/pressure acquisition.
 */

#include "sensor_service.h"
#include <string.h>

esp_err_t sensor_service_init(sensor_service_t *s)
{
    if (!s)
        return ESP_ERR_INVALID_ARG;

    memset(s, 0, sizeof(*s)); // Reset the complete service state

    /* Initialize the embedded BMP280 driver context. */
    esp_err_t e = bmp280_init(&s->bmp);

    s->ready = (e == ESP_OK); // Record initialization result

    return e; // Propagate driver status to caller
}

esp_err_t sensor_service_read(
    sensor_service_t *s,
    int32_t *t,
    uint32_t *p)
{
    /* Reject NULL service or output pointers. */
    if (!s || !t || !p)
        return ESP_ERR_INVALID_ARG;

    /* Clear outputs to prevent reuse of stale measurements. */
    *t = 0;
    *p = 0;

    /* Simulate a communication timeout for negative testing. */
    if (s->inject_timeout)
        return ESP_ERR_TIMEOUT;

    if (!s->ready)
        return ESP_ERR_INVALID_STATE;

    /* Use temporary outputs to avoid publishing partial data. */
    int32_t new_temp = 0;
    uint32_t new_pressure = 0;

    esp_err_t e = bmp280_read(
        &s->bmp,
        &new_temp,
        &new_pressure);

    if (e != ESP_OK)
        return e;

    /* Reject measurements outside application-defined limits. */
    if (new_temp < -4000 || new_temp > 8500 ||
        new_pressure < 30000 || new_pressure > 110000)
        return ESP_ERR_INVALID_RESPONSE;

    /* Publish both measurements only after validation. */
    *t = new_temp;
    *p = new_pressure;

    return ESP_OK;
}
