#pragma once

#include <cstdint>

namespace app_config
{

enum class TransportType {
    USBCable,
    WiFi
};

constexpr TransportType transport_type = TransportType::USBCable;

/* WiFi Configuration - provide your WiFi credentials for WiFi transport */
constexpr const char *WIFI_SSID = "YOUR_WIFI_SSID";
constexpr const char *WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

constexpr float PERSON_SCORE_THRESHOLD = 0.5f;
constexpr float FACE_SCORE_THRESHOLD = 0.5f;
constexpr int JPEG_QUALITY = 80;

/* Map of pins for Seeed Studio XIAO ESP32S3 Sense */
constexpr int CAM_PIN_PWDN = -1;
constexpr int CAM_PIN_RESET = -1;
constexpr int CAM_PIN_XCLK = 10;
constexpr int CAM_PIN_SIOD = 40;
constexpr int CAM_PIN_SIOC = 39;

constexpr int CAM_PIN_D7 = 48; // Y9
constexpr int CAM_PIN_D6 = 11; // Y8
constexpr int CAM_PIN_D5 = 12; // Y7
constexpr int CAM_PIN_D4 = 14; // Y6
constexpr int CAM_PIN_D3 = 16; // Y5
constexpr int CAM_PIN_D2 = 18; // Y4
constexpr int CAM_PIN_D1 = 17; // Y3
constexpr int CAM_PIN_D0 = 15; // Y2

constexpr int CAM_PIN_VSYNC = 38;
constexpr int CAM_PIN_HREF = 47;
constexpr int CAM_PIN_PCLK = 13;

/* active -> low */
constexpr int STATUS_LED_GPIO = 21;
constexpr bool STATUS_LED_ACTIVE_LOW = true;
constexpr int  STATUS_LED_BLINK_MS   = 50;

} // namespace app_config
