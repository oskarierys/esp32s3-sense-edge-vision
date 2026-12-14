#include "usb_serial_stream.hpp"
#include "driver/usb_serial_jtag.h"
#include "esp_log.h"
#include "frame_protocol.hpp"
#include "freertos/FreeRTOS.h"

namespace transport {

bool UsbSerialStream::startStream() {
    if (!usb_serial_jtag_is_driver_installed()) {
        usb_serial_jtag_driver_config_t cfg = USB_SERIAL_JTAG_DRIVER_CONFIG_DEFAULT();
        cfg.tx_buffer_size = 32768;
        cfg.rx_buffer_size = 1024;
        if (usb_serial_jtag_driver_install(&cfg) != ESP_OK) {
            return false;
        }
    }
    /* Quiet ASCII logs on serial port to not binary stream of video */
    esp_log_level_set("*", ESP_LOG_NONE);
    return true;
}

void UsbSerialStream::sendFrame(const uint8_t *jpeg_data, size_t jpeg_len,
                                const vision::DetectionTelemetry &telemetry) {
    if (!usb_serial_jtag_is_connected()) return;

    auto packet = protocol::packFrame(jpeg_data, jpeg_len, telemetry);
    size_t sent = 0;

    while (sent < packet.size()) {
        size_t chunk = packet.size() - sent;
        int written = usb_serial_jtag_write_bytes(
            packet.data() + sent, chunk, pdMS_TO_TICKS(100));
        if (written <= 0) {
            /* No client -> break */
            break;
        }
        sent += static_cast<size_t>(written);
    }
}

} // namespace transport