#pragma once

#include "driver/gpio.h"
#include <cstdint>

namespace led {

void blinkLedInit(gpio_num_t gpio_pin, bool active_low);
void blinkLedSet(bool is_on);
void blinkLedPulse(uint32_t duration_time_ms);

} // namespace led
