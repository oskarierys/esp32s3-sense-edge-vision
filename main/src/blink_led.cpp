#include "blink_led.hpp"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace led {

namespace {
gpio_num_t s_led_pin    = GPIO_NUM_NC;
bool       s_active_low = true;
} // namespace

void blinkLedInit(gpio_num_t gpio_pin, bool active_low) {
    /*
     * TODO (Task 1 - Pin Initialization):
     *  1. Save gpio_pin and active_low into s_led_pin and s_active_low.
     *  2. Return early if s_led_pin == GPIO_NUM_NC.
     *  3. Reset the pin using gpio_reset_pin().
     *  4. Configure the pin as output (GPIO_MODE_OUTPUT) using gpio_set_direction().
     *  5. Set the initial LED state to OFF (e.g. call blinkLedSet(false)).
     *
     * Note: On Seeed Studio XIAO ESP32S3 Sense, GPIO 21 is active-low
     *       (logic 0 = LED ON, logic 1 = LED OFF).
     */
    (void)gpio_pin;
    (void)active_low;
    (void)s_led_pin;
    (void)s_active_low;
}

void blinkLedSet(bool is_on) {
    /*
     * TODO (Task 2 - LED State Control):
     *  1. Return early if s_led_pin == GPIO_NUM_NC.
     *  2. Compute the logic level based on is_on and s_active_low:
     *       - active-low  (s_active_low == true):  is_on -> 0, !is_on -> 1
     *       - active-high (s_active_low == false): is_on -> 1, !is_on -> 0
     *  3. Apply the level using gpio_set_level().
     */
    (void)is_on;
}

void blinkLedPulse(uint32_t duration_time_ms) {
    /*
     * TODO (Task 3 - Optional Short Blink):
     *  1. Return early if s_led_pin == GPIO_NUM_NC.
     *  2. Turn the LED ON using blinkLedSet(true).
     *  3. Wait duration_time_ms using vTaskDelay(pdMS_TO_TICKS(...)).
     *  4. Turn the LED OFF using blinkLedSet(false).
     *
     * Hint: To test pulsing instead of steady LED on detection, replace
     *       led::blinkLedSet(any_detected) in main.cpp with:
     *       if (any_detected) led::blinkLedPulse(app_config::STATUS_LED_BLINK_MS);
     */
    (void)duration_time_ms;
}

} // namespace led
