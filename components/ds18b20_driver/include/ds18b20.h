/**
 * @file ds18b20.h
 * @brief Driver modular para DS18B20 con CRC8 - Diego, no toques el GPIO acá, usá el main.
 */
#pragma once

#include "driver/gpio.h"
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SENSOR_TEMP_ERROR -127.0f

typedef struct {
    gpio_num_t pin;
    bool initialized;
} ds18b20_t;

/**
 * @brief Inicializa el GPIO en modo Open Drain y verifica presencia.
 */
void ds18b20_init(ds18b20_t *sensor, gpio_num_t pin);

/**
 * @brief Lee la temperatura realizando verificación de integridad CRC8.
 * @return float Temperatura o SENSOR_TEMP_ERROR si falló el bus o el CRC.
 */
float ds18b20_read_temp(ds18b20_t *sensor);

#ifdef __cplusplus
}
#endif
