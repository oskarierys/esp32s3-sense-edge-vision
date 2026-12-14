#include "wifi_server.hpp"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "freertos/event_groups.h"
#include <cstdio>
#include <cstring>

namespace transport {

namespace {
const char *TAG = "WIFI_MJPEG";
EventGroupHandle_t s_wifi_events = nullptr;
constexpr int WIFI_CONNECTED_BIT = BIT0;

void wifiEventHandler(void *, esp_event_base_t base, int32_t id, void *data) {
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        esp_wifi_connect();
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        auto *ev = static_cast<ip_event_got_ip_t *>(data);
        ESP_LOGI(TAG, "Stream gotowy: http://" IPSTR "/stream", IP2STR(&ev->ip_info.ip));
        xEventGroupSetBits(s_wifi_events, WIFI_CONNECTED_BIT);
    }
}
} // namespace

WifiServer::WifiMjpegServer(const char *ssid, const char *password)
    : m_ssid(ssid), m_password(password) {
    m_mutex = xSemaphoreCreateMutex();
    m_frame_ready = xSemaphoreCreateBinary();
}

void WifiServer::initWifiSta() {
    s_wifi_events = xEventGroupCreate();
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        WIFI_EVENT, ESP_EVENT_ANY_ID, &wifiEventHandler, nullptr, nullptr));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        IP_EVENT, IP_EVENT_STA_GOT_IP, &wifiEventHandler, nullptr, nullptr));

    wifi_config_t wifi_cfg = {};
    std::strncpy(reinterpret_cast<char *>(wifi_cfg.sta.ssid), m_ssid, sizeof(wifi_cfg.sta.ssid));
    std::strncpy(reinterpret_cast<char *>(wifi_cfg.sta.password), m_password, sizeof(wifi_cfg.sta.password));
    wifi_cfg.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_cfg));
    ESP_ERROR_CHECK(esp_wifi_start());
    esp_wifi_set_ps(WIFI_PS_NONE);

    xEventGroupWaitBits(s_wifi_events, WIFI_CONNECTED_BIT, pdFALSE, pdTRUE, portMAX_DELAY);
}

bool WifiServer::start() {
    initWifiSta();

    httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
    cfg.server_port = 80;
    cfg.stack_size = 8192;

    if (httpd_start(&m_server, &cfg) != ESP_OK) return false;

    httpd_uri_t index_uri = {"/", HTTP_GET, &WifiMjpegServer::indexHandler, this};
    httpd_uri_t stream_uri = {"/stream", HTTP_GET, &WifiMjpegServer::streamHandler, this};
    httpd_register_uri_handler(m_server, &index_uri);
    httpd_register_uri_handler(m_server, &stream_uri);
    return true;
}

void WifiServer::sendFrame(const uint8_t *jpeg_data, size_t jpeg_len,
                                const vision::FrameTelemetry &) {
    if (!jpeg_data || jpeg_len == 0) return;

    if (xSemaphoreTake(m_mutex, pdMS_TO_TICKS(10)) == pdTRUE) {
        m_latest_jpeg.assign(jpeg_data, jpeg_data + jpeg_len);
        xSemaphoreGive(m_mutex);
        xSemaphoreGive(m_frame_ready);
    }
}

esp_err_t WifiServer::indexHandler(httpd_req_t *req) {
    const char *html =
        "<!DOCTYPE html><html><head><meta charset='utf-8'>"
        "<title>XIAO ESP32-S3 Edge AI</title>"
        "<style>body{background:#0f172a;color:#f8fafc;font-family:sans-serif;text-align:center;}"
        "img{border:2px solid #22c55e;border-radius:8px;width:640px;max-width:95vw;}</style>"
        "</head><body><h2>XIAO ESP32S3 Sense — Edge AI Stream</h2>"
        "<img src='/stream'/></body></html>";
    httpd_resp_set_type(req, "text/html");
    return httpd_resp_send(req, html, HTTPD_RESP_USE_STRLEN);
}

esp_err_t WifiServer::streamHandler(httpd_req_t *req) {
    auto *self = static_cast<WifiMjpegServer *>(req->user_ctx);
    static const char *CONTENT_TYPE = "multipart/x-mixed-replace;boundary=frame";
    static const char *BOUNDARY     = "\r\n--frame\r\n";
    static const char *PART_FMT     = "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

    char part_buf[64];
    std::vector<uint8_t> local_frame;

    httpd_resp_set_type(req, CONTENT_TYPE);
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");

    while (true) {
        if (xSemaphoreTake(self->m_frame_ready, pdMS_TO_TICKS(1000)) != pdTRUE) {
            continue;
        }

        if (xSemaphoreTake(self->m_mutex, pdMS_TO_TICKS(20)) == pdTRUE) {
            local_frame.swap(self->m_latest_jpeg);
            xSemaphoreGive(self->m_mutex);
        }

        if (local_frame.empty()) continue;

        esp_err_t res = httpd_resp_send_chunk(req, BOUNDARY, std::strlen(BOUNDARY));
        if (res == ESP_OK) {
            int hlen = std::snprintf(part_buf, sizeof(part_buf), PART_FMT,
                                     static_cast<unsigned>(local_frame.size()));
            res = httpd_resp_send_chunk(req, part_buf, hlen);
        }
        if (res == ESP_OK) {
            res = httpd_resp_send_chunk(req, reinterpret_cast<const char *>(local_frame.data()),
                                        local_frame.size());
        }
        local_frame.clear();

        if (res != ESP_OK) break;
    }

    return ESP_OK;
}

} // namespace transport