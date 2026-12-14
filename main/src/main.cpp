#include "app_config.hpp"
#include "camera_driver.hpp"
#include "driver/gpio.h"
#include "edge_detector.hpp"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "img_converters.h"
#include "nvs_flash.h"
#include "overlay_render.hpp"
#include "usb_serial_stream.hpp"
#include "wifi_server.hpp"
#include <cstdlib>
#include <memory>

static const char *TAG = "MAIN_APP";

extern "C" void app_main(void) {
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    const auto led_pin = static_cast<gpio_num_t>(app_config::STATUS_LED_GPIO);
    gpio_reset_pin(led_pin);
    gpio_set_direction(led_pin, GPIO_MODE_OUTPUT);
    gpio_set_level(led_pin, 1);

    hw::CameraDriver camera;
    ESP_ERROR_CHECK(camera.init(FRAMESIZE_QVGA));

    vision::EdgeDetector detector(app_config::PERSON_SCORE_THRESHOLD,
                                  app_config::FACE_SCORE_THRESHOLD);

    std::unique_ptr<transport::IStreamTransport> stream;
    if constexpr (app_config::transport_type == app_config::TransportType::USBCable) {
        stream = std::make_unique<transport::UsbSerialStream>();
    } else {
        stream = std::make_unique<transport::WifiServer>(
            app_config::WIFI_SSID, app_config::WIFI_PASSWORD);
    }

    if (!stream->startStream()) {
        ESP_LOGE(TAG, "Can't open the transport layer");
        return;
    }

    while (true) {
        int64_t t_cycle_start = esp_timer_get_time();

        auto frame = camera.captureFrame();
        if (!frame) {
            vTaskDelay(pdMS_TO_TICKS(10));
            continue;
        }

        /* Edge AI (face and body) */
        auto detections = detector.detect(frame->buf, frame->width, frame->height);

        /* Overlay detection and labels directly in PSRAM memory */
        auto *pixels = reinterpret_cast<uint16_t *>(frame->buf);
        vision::OverlayRender::renderDetectedObjects(pixels, frame->width, frame->height, detections);

        bool any_detected = (!detections.person.empty() || !detections.face.empty());
        gpio_set_level(led_pin, any_detected ? 0 : 1);

        /* Compression and releasing DMA */
        uint8_t *jpg_buf = nullptr;
        size_t jpg_len   = 0;
        bool ok = frame2jpg(frame.get(), app_config::JPEG_QUALITY, &jpg_buf, &jpg_len);
        frame.release();

        if (!ok || !jpg_buf) continue;

        uint32_t total_ms = static_cast<uint32_t>((esp_timer_get_time() - t_cycle_start) / 1000);
        vision::DetectionTelemetry telemetry = {
            .person_count      = static_cast<uint16_t>(detections.person.size()),
            .face_count        = static_cast<uint16_t>(detections.face.size()),
            .inference_time_ms = static_cast<uint16_t>(detections.inference_time_ms),
            .total_time_ms     = static_cast<uint16_t>(total_ms),
        };

        /* Sends frame with overlay detection */
        stream->sendFrame(jpg_buf, jpg_len, telemetry);
        std::free(jpg_buf);
    }
}