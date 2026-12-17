#include "bmp280.h"
#include "driver/i2c.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include <string.h>

#define PORT I2C_NUM_0
#define TIMEOUT pdMS_TO_TICKS(100)

static const char *TAG = "BMP280";

/* Read n bytes starting at a BMP280 register. */
static esp_err_t rd(
    uint8_t addr,
    uint8_t reg,
    uint8_t *out,
    size_t n)
{
    return i2c_master_write_read_device(
        PORT, addr, &reg, 1, out, n, TIMEOUT);
}

/* Write one byte to a BMP280 register. */
static esp_err_t wr(uint8_t addr, uint8_t reg, uint8_t val)
{
    uint8_t b[2] = {reg, val};

    return i2c_master_write_to_device(
        PORT, addr, b, 2, TIMEOUT);
}

/* Decode a little-endian unsigned 16-bit calibration value. */
static uint16_t u16(const uint8_t *p)
{
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

esp_err_t bmp280_init(bmp280_t *d)
{
    ESP_LOGI(TAG, "Starting BMP280 initialization");

    if (!d)
    {
        ESP_LOGE(TAG, "NULL driver context");
        return ESP_ERR_INVALID_ARG;
    }

    memset(d, 0, sizeof(*d));

    /* Stage 1: Configure I2C peripheral. */
    i2c_config_t cfg = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = 21,
        .scl_io_num = 22,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = 100000};

    esp_err_t e = i2c_param_config(PORT, &cfg);

    if (e != ESP_OK)
    {
        ESP_LOGE(TAG, "I2C configuration failed: %s",
                 esp_err_to_name(e));
        return e;
    }

    ESP_LOGI(TAG, "I2C configuration successful");

    /* Stage 2: Install I2C driver. */
    e = i2c_driver_install(PORT, cfg.mode, 0, 0, 0);

    if (e != ESP_OK && e != ESP_ERR_INVALID_STATE)
    {
        ESP_LOGE(TAG, "I2C driver installation failed: %s",
                 esp_err_to_name(e));
        return e;
    }

    ESP_LOGI(TAG, "I2C driver status: %s",
             esp_err_to_name(e));

    /* Stages 3 and 4: Probe addresses and verify chip ID. */
    uint8_t id = 0;

    for (uint8_t a = 0x76; a <= 0x77; a++)
    {
        id = 0;

        ESP_LOGI(TAG, "Probing address 0x%02X",
                 (unsigned)a);

        e = rd(a, 0xD0, &id, 1);

        if (e != ESP_OK)
        {
            ESP_LOGW(TAG, "Address 0x%02X read failed: %s",
                     (unsigned)a, esp_err_to_name(e));
            continue;
        }

        ESP_LOGI(TAG, "Address 0x%02X returned chip ID 0x%02X",
                 (unsigned)a, (unsigned)id);

        if (id == 0x58)
        {
            d->addr = a;
            break;
        }

        ESP_LOGW(TAG, "Unexpected chip ID: 0x%02X",
                 (unsigned)id);
    }

    if (!d->addr)
    {
        ESP_LOGE(TAG, "BMP280 not found at 0x76 or 0x77");
        return ESP_ERR_NOT_FOUND;
    }

    ESP_LOGI(TAG, "BMP280 detected at 0x%02X",
             (unsigned)d->addr);

    /* Stage 5: Read calibration coefficients. */
    uint8_t c[24];

    e = rd(d->addr, 0x88, c, sizeof(c));

    if (e != ESP_OK)
    {
        ESP_LOGE(TAG, "Calibration read failed: %s",
                 esp_err_to_name(e));
        return e;
    }

    d->t1 = u16(c);
    d->t2 = (int16_t)u16(c + 2);
    d->t3 = (int16_t)u16(c + 4);

    d->p1 = u16(c + 6);
    d->p2 = (int16_t)u16(c + 8);
    d->p3 = (int16_t)u16(c + 10);
    d->p4 = (int16_t)u16(c + 12);
    d->p5 = (int16_t)u16(c + 14);
    d->p6 = (int16_t)u16(c + 16);
    d->p7 = (int16_t)u16(c + 18);
    d->p8 = (int16_t)u16(c + 20);
    d->p9 = (int16_t)u16(c + 22);

    /* Stage 6: Validate calibration coefficients. */
    ESP_LOGI(TAG, "Calibration: t1=%u, p1=%u",
             (unsigned)d->t1, (unsigned)d->p1);

    if (!d->t1 || !d->p1)
    {
        ESP_LOGE(TAG, "Invalid calibration coefficients");
        return ESP_ERR_INVALID_RESPONSE;
    }

    /* Stage 7: Configure measurement mode. */
    e = wr(d->addr, 0xF4, 0x27);

    if (e != ESP_OK)
    {
        ESP_LOGE(TAG, "CTRL_MEAS write failed: %s",
                 esp_err_to_name(e));
        return e;
    }

    ESP_LOGI(TAG, "Measurement mode configured");

    /* Stage 8: Configure standby and filtering. */
    e = wr(d->addr, 0xF5, 0xA0);

    if (e != ESP_OK)
    {
        ESP_LOGE(TAG, "CONFIG write failed: %s",
                 esp_err_to_name(e));
        return e;
    }

    ESP_LOGI(TAG, "BMP280 initialization successful");

    return ESP_OK;
}

esp_err_t bmp280_read(bmp280_t *d, int32_t *t, uint32_t *p)
{
    if (!d || !t || !p || !d->addr)
        return ESP_ERR_INVALID_ARG;

    /* Read six consecutive pressure/temperature ADC bytes. */
    uint8_t b[6];

    esp_err_t e = rd(d->addr, 0xF7, b, 6);
    if (e != ESP_OK)
        return e;

    /* Assemble two unsigned 20-bit ADC measurements. */
    int32_t ap = ((int32_t)b[0] << 12) |
                 ((int32_t)b[1] << 4) |
                 (b[2] >> 4);

    int32_t at = ((int32_t)b[3] << 12) |
                 ((int32_t)b[4] << 4) |
                 (b[5] >> 4);

    /* 0x80000 indicates a skipped/unavailable measurement. */
    if (ap == 0x80000 || at == 0x80000)
        return ESP_ERR_INVALID_RESPONSE;

    /* Bosch integer temperature compensation. */
    int32_t v1 = ((((at >> 3) -
                    ((int32_t)d->t1 << 1))) *
                  ((int32_t)d->t2)) >>
                 11;

    int32_t v2 = (((((at >> 4) - (int32_t)d->t1) *
                    ((at >> 4) - (int32_t)d->t1)) >>
                   12) *
                  ((int32_t)d->t3)) >>
                 14;

    d->t_fine = v1 + v2;
    *t = (d->t_fine * 5 + 128) >> 8;

    /* Bosch 64-bit integer pressure compensation. */
    int64_t x = (int64_t)d->t_fine - 128000;
    int64_t y = x * x * (int64_t)d->p6;

    y = y + ((x * (int64_t)d->p5) << 17);
    y = y + (((int64_t)d->p4) << 35);

    x = ((x * x * (int64_t)d->p3) >> 8) +
        ((x * (int64_t)d->p2) << 12);

    x = (((((int64_t)1) << 47) + x) *
         ((int64_t)d->p1)) >>
        33;

    /* Prevent division by zero during compensation. */
    if (x == 0)
        return ESP_ERR_INVALID_RESPONSE;

    int64_t q = 1048576 - ap;

    q = (((q << 31) - y) * 3125) / x;

    x = (((int64_t)d->p9) * (q >> 13) *
         (q >> 13)) >>
        25;

    y = (((int64_t)d->p8) * q) >> 19;

    q = ((q + x + y) >> 8) +
        (((int64_t)d->p7) << 4);

    /* Reject negative or overflowing pressure values. */
    if (q < 0 || (q >> 8) > UINT32_MAX)
        return ESP_ERR_INVALID_RESPONSE;

    *p = (uint32_t)(q >> 8);

    return ESP_OK;
}
