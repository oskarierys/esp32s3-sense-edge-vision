#include "camera_driver.hpp"
#include "app_config.hpp"

namespace hw {

esp_err_t CameraDriver::init(framesize_t frame_size) {
    camera_config_t cfg = {};
    cfg.pin_pwdn     = config::CAM_PIN_PWDN;
    cfg.pin_reset    = config::CAM_PIN_RESET;
    cfg.pin_xclk     = config::CAM_PIN_XCLK;
    cfg.pin_sccb_sda = config::CAM_PIN_SIOD;
    cfg.pin_sccb_scl = config::CAM_PIN_SIOC;

    cfg.pin_d7       = config::CAM_PIN_D7;
    cfg.pin_d6       = config::CAM_PIN_D6;
    cfg.pin_d5       = config::CAM_PIN_D5;
    cfg.pin_d4       = config::CAM_PIN_D4;
    cfg.pin_d3       = config::CAM_PIN_D3;
    cfg.pin_d2       = config::CAM_PIN_D2;
    cfg.pin_d1       = config::CAM_PIN_D1;
    cfg.pin_d0       = config::CAM_PIN_D0;

    cfg.pin_vsync    = config::CAM_PIN_VSYNC;
    cfg.pin_href     = config::CAM_PIN_HREF;
    cfg.pin_pclk     = config::CAM_PIN_PCLK;

    cfg.xclk_freq_hz = 20000000;
    cfg.ledc_timer   = LEDC_TIMER_0;
    cfg.ledc_channel = LEDC_CHANNEL_0;

    cfg.pixel_format = PIXFORMAT_RGB565;
    cfg.frame_size   = frame_size;
    cfg.fb_count     = 2;
    cfg.fb_location  = CAMERA_FB_IN_PSRAM;
    cfg.grab_mode    = CAMERA_GRAB_LATEST;

    return esp_camera_init(&cfg);
}

CameraDriver::FrameGuard CameraDriver::captureFrame() {
    return FrameGuard(esp_camera_fb_get());
}

} // namespace hw