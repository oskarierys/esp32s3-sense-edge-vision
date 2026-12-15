#include "blink_led.hpp"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace led {

namespace {
gpio_num_t s_led_pin    = GPIO_NUM_NC;
bool       s_active_low = true;
} // namespace

void blinkLedInit(gpio_num_t gpio_pin, bool active_low) {
    s_led_pin    = gpio_pin;
    s_active_low = active_low;

    if (s_led_pin == GPIO_NUM_NC) {
        return;
    }

    gpio_reset_pin(s_led_pin);
    gpio_set_direction(s_led_pin, GPIO_MODE_OUTPUT);
    blinkLedSet(false);
}

void blinkLedSet(bool is_on) {
    if (s_led_pin == GPIO_NUM_NC) {
        return;
    }

    const int level = s_active_low ? (is_on ? 0 : 1) : (is_on ? 1 : 0);
    gpio_set_level(s_led_pin, level);
}

void blinkLedPulse(uint32_t duration_time_ms) {
    if (s_led_pin == GPIO_NUM_NC) {
        return;
    }

    blinkLedSet(true);
    vTaskDelay(pdMS_TO_TICKS(duration_time_ms));
    blinkLedSet(false);
}

} // namespace led


