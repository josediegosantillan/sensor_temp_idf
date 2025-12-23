#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "ds18b20.h"

static const char *TAG = "CONTROL_BIMOTOR";

// Definimos los dos pines
#define PIN_TANQUE  GPIO_NUM_32
#define PIN_RETORNO GPIO_NUM_33

void vTaskTermometros(void *pvParameters) {
    // Creamos dos instancias independientes
    ds18b20_t sensor_tanque;
    ds18b20_t sensor_retorno;

    // Inicializamos cada uno en su pin
    ESP_LOGI(TAG, "Inicializando sensores...");
    ds18b20_init(&sensor_tanque, PIN_TANQUE);
    ds18b20_init(&sensor_retorno, PIN_RETORNO);

    while (1) {
        // Leemos el primero
        float t1 = ds18b20_read_temp(&sensor_tanque);
        // Leemos el segundo
        float t2 = ds18b20_read_temp(&sensor_retorno);

        ESP_LOGI(TAG, "============================");
        
        if (t1 != SENSOR_TEMP_ERROR) {
            ESP_LOGI(TAG, "TANQUE:   %.2f °C", t1);
        } else {
            ESP_LOGE(TAG, "ERROR TANQUE (GPIO 32)");
        }

        if (t2 != SENSOR_TEMP_ERROR) {
            ESP_LOGI(TAG, "RETORNO:  %.2f °C", t2);
        } else {
            ESP_LOGE(TAG, "ERROR RETORNO (GPIO 33)");
        }
        
        ESP_LOGI(TAG, "============================");

        // Esperamos 5 segundos para la próxima vuelta
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}

void app_main(void) {
    // Lanzamos la tarea
    xTaskCreatePinnedToCore(vTaskTermometros, "Task_Dual_Temp", 4096, NULL, 5, NULL, 1);
}