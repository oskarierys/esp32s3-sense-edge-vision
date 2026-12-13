#pragma once

#include "stream_transport.hpp"

namespace transport {

class UsbSerialStream : public IStreamTransport {
public:
    bool startStream() override;
    void sendFrame(const uint8_t *jpeg_data, size_t jpeg_size, const vision::DetectionTelemetry &telemetry) override;
};

} // namespace transport
