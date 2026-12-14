#include "camera_driver.hpp"
#include "app_config.hpp"

namespace hw {

esp_err_t CameraDriver::init(framesize_t frame_size) {
    camera_config_t cfg = {};
    cfg.pin_pwdn     = app_config::CAM_PIN_PWDN;
    cfg.pin_reset    = app_config::CAM_PIN_RESET;
    cfg.pin_xclk     = app_config::CAM_PIN_XCLK;
    cfg.pin_sccb_sda = app_config::CAM_PIN_SIOD;
    cfg.pin_sccb_scl = app_config::CAM_PIN_SIOC;

    cfg.pin_d7       = app_config::CAM_PIN_D7;
    cfg.pin_d6       = app_config::CAM_PIN_D6;
    cfg.pin_d5       = app_config::CAM_PIN_D5;
    cfg.pin_d4       = app_config::CAM_PIN_D4;
    cfg.pin_d3       = app_config::CAM_PIN_D3;
    cfg.pin_d2       = app_config::CAM_PIN_D2;
    cfg.pin_d1       = app_config::CAM_PIN_D1;
    cfg.pin_d0       = app_config::CAM_PIN_D0;

    cfg.pin_vsync    = app_config::CAM_PIN_VSYNC;
    cfg.pin_href     = app_config::CAM_PIN_HREF;
    cfg.pin_pclk     = app_config::CAM_PIN_PCLK;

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