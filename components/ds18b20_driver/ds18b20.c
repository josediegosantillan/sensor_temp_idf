/**
 * @file ds18b20.c
 * @brief Implementación optimizada con esp_rom_delay y modo Open Drain.
 */
#include "ds18b20.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "DS18B20_DRV";
static portMUX_TYPE ds18b20_mux = portMUX_INITIALIZER_UNLOCKED;

// Comandos del sensor
#define DS18_SKIP_ROM       0xCC
#define DS18_CONVERT_T      0x44
#define DS18_READ_SCRATCH   0xBE

/**
 * @brief Calcula el CRC8 para validar la trama de datos del sensor.
 */
static uint8_t ds18b20_crc8(uint8_t *data, uint8_t len) {
    uint8_t crc = 0;
    for (uint8_t i = 0; i < len; i++) {
        uint8_t inbyte = data[i];
        for (uint8_t j = 0; j < 8; j++) {
            uint8_t mix = (crc ^ inbyte) & 0x01;
            crc >>= 1;
            if (mix) crc ^= 0x8C;
            inbyte >>= 1;
        }
    }
    return crc;
}

static bool ds18b20_reset(gpio_num_t pin) {
    bool presence = false;
    portENTER_CRITICAL(&ds18b20_mux);
    gpio_set_level(pin, 0);
    esp_rom_delay_us(480);
    gpio_set_level(pin, 1); // Modo OD: Liberar bus
    esp_rom_delay_us(70);
    presence = !gpio_get_level(pin);
    portEXIT_CRITICAL(&ds18b20_mux);
    esp_rom_delay_us(410);
    return presence;
}

static void ds18b20_write_bit(gpio_num_t pin, uint8_t bit) {
    portENTER_CRITICAL(&ds18b20_mux);
    gpio_set_level(pin, 0);
    if (bit) {
        esp_rom_delay_us(6);
        gpio_set_level(pin, 1);
        esp_rom_delay_us(64);
    } else {
        esp_rom_delay_us(60);
        gpio_set_level(pin, 1);
        esp_rom_delay_us(10);
    }
    portEXIT_CRITICAL(&ds18b20_mux);
}

static uint8_t ds18b20_read_bit(gpio_num_t pin) {
    uint8_t bit = 0;
    portENTER_CRITICAL(&ds18b20_mux);
    gpio_set_level(pin, 0);
    esp_rom_delay_us(3);
    gpio_set_level(pin, 1);
    esp_rom_delay_us(10);
    bit = gpio_get_level(pin);
    portEXIT_CRITICAL(&ds18b20_mux);
    esp_rom_delay_us(53);
    return bit;
}

static void ds18b20_write_byte(gpio_num_t pin, uint8_t data) {
    for (int i = 0; i < 8; i++) ds18b20_write_bit(pin, (data >> i) & 1);
}

static uint8_t ds18b20_read_byte(gpio_num_t pin) {
    uint8_t data = 0;
    for (int i = 0; i < 8; i++) data |= (ds18b20_read_bit(pin) << i);
    return data;
}

void ds18b20_init(ds18b20_t *sensor, gpio_num_t pin) {
    sensor->pin = pin;
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << pin),
        .mode = GPIO_MODE_INPUT_OUTPUT_OD,
        .pull_up_en = GPIO_PULLUP_ENABLE, // Pull-up interno de respaldo
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&io_conf);
    sensor->initialized = ds18b20_reset(pin);
}

float ds18b20_read_temp(ds18b20_t *sensor) {
    if (sensor == NULL || !sensor->initialized) return SENSOR_TEMP_ERROR;
    
    uint8_t scratchpad[9];

    if (!ds18b20_reset(sensor->pin)) return SENSOR_TEMP_ERROR;
    ds18b20_write_byte(sensor->pin, DS18_SKIP_ROM);
    ds18b20_write_byte(sensor->pin, DS18_CONVERT_T);
    
    vTaskDelay(pdMS_TO_TICKS(750)); // Tiempo para resolución de 12 bits
    
    if (!ds18b20_reset(sensor->pin)) return SENSOR_TEMP_ERROR;
    ds18b20_write_byte(sensor->pin, DS18_SKIP_ROM);
    ds18b20_write_byte(sensor->pin, DS18_READ_SCRATCH);
    
    for (int i = 0; i < 9; i++) scratchpad[i] = ds18b20_read_byte(sensor->pin);

    // Verificación CRC8
    if (ds18b20_crc8(scratchpad, 8) != scratchpad[8]) {
        ESP_LOGE(TAG, "CRC Error! Interferencia detectada.");
        return SENSOR_TEMP_ERROR;
    }

    int16_t raw = (scratchpad[1] << 8) | scratchpad[0];
    return (float)raw / 16.0f;
}
