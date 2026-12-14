#pragma once

#include "esp_http_server.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "stream_transport.hpp"
#include <vector>

namespace transport {

class WifiServer : public IStreamTransport {
public:
    WifiServer(const char *ssid, const char *password);
    bool startStream() override;
    void sendFrame(const uint8_t *jpeg_data, size_t jpeg_len, const vision::DetectionTelemetry &telemetry) override;

private:
    const char *m_ssid;
    const char *m_password;
    httpd_handle_t m_server = nullptr;

    SemaphoreHandle_t m_mutex = nullptr;
    SemaphoreHandle_t m_frame_ready = nullptr;
    std::vector<uint8_t> m_latest_jpeg;

    void initWifiSta();
    static esp_err_t indexHandler(httpd_req_t *req);
    static esp_err_t streamHandler(httpd_req_t *req); 
};

} // namespace transport
