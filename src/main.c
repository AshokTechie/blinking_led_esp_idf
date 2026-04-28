#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "led.h"

void app_main(void)
{
    configure_led();

    while (1) {
        set_led_color(COLOR_RED);
        vTaskDelay(4000 / portTICK_PERIOD_MS);

        set_led_color(COLOR_GREEN);
        vTaskDelay(4000 / portTICK_PERIOD_MS);

        set_led_color(COLOR_BLUE);
        vTaskDelay(4000 / portTICK_PERIOD_MS);
    }
}