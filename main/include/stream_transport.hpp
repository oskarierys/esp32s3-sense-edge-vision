#pragma once

#include "detection_types.hpp"
#include <cstddef>
#include <cstdint>

namespace transport {

class IStreamTransport {
public:
    virtual ~IStreamTransport() = default;
    virtual bool startStream() = 0;
    virtual void sendFrame(const uint8_t *jpeg_data, size_t jpeg_size, const vision::DetectionTelemetry &telemetry) = 0;
};

} // namespace transport
