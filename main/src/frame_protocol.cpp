#include "frame_protocol.hpp"
#include <cstring>

namespace protocol {

namespace {

void writeU32LE(uint8_t *dst, uint32_t val) {
    dst[0] = static_cast<uint8_t>(val & 0xFF);
    dst[1] = static_cast<uint8_t>((val >> 8) & 0xFF);
    dst[2] = static_cast<uint8_t>((val >> 16) & 0xFF);
    dst[3] = static_cast<uint8_t>((val >> 24) & 0xFF);
}

void writeU16LE(uint8_t *dst, uint16_t val) {
    dst[0] = static_cast<uint8_t>(val & 0xFF);
    dst[1] = static_cast<uint8_t>((val >> 8) & 0xFF);
}

uint32_t readU32LE(const uint8_t *src) {
    return static_cast<uint32_t>(src[0]) |
           (static_cast<uint32_t>(src[1]) << 8) |
           (static_cast<uint32_t>(src[2]) << 16) |
           (static_cast<uint32_t>(src[3]) << 24);
}

uint16_t readU16LE(const uint8_t *src) {
    return static_cast<uint16_t>(src[0]) |
           (static_cast<uint16_t>(src[1]) << 8);
}

} // namespace

uint16_t computeCrc16(const uint8_t *data, size_t length) {
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < length; ++i) {
        crc ^= static_cast<uint16_t>(data[i]) << 8;
        for (int bit = 0; bit < 8; ++bit) {
            if (crc & 0x8000) {
                crc = static_cast<uint16_t>((crc << 1) ^ 0x1021);
            } else {
                crc = static_cast<uint16_t>(crc << 1);
            }
        }
    }
    return crc;
}

std::vector<uint8_t> packFrame(const uint8_t *jpeg_data, size_t jpeg_len,
                               const vision::DetectionTelemetry &telemetry) {
    std::vector<uint8_t> packet(HEADER_SIZE + jpeg_len + FOOTER_SIZE);

    std::memcpy(packet.data(), MAGIC_BYTES.data(), MAGIC_BYTES.size());
    writeU32LE(packet.data() + 4, static_cast<uint32_t>(jpeg_len));
    writeU16LE(packet.data() + 8, telemetry.person_count);
    writeU16LE(packet.data() + 10, telemetry.face_count);
    writeU16LE(packet.data() + 12, telemetry.inference_time_ms);
    writeU16LE(packet.data() + 14, telemetry.total_time_ms);

    if (jpeg_data && jpeg_len > 0) {
        std::memcpy(packet.data() + HEADER_SIZE, jpeg_data, jpeg_len);
    }

    uint16_t crc = computeCrc16(packet.data(), HEADER_SIZE + jpeg_len);
    writeU16LE(packet.data() + HEADER_SIZE + jpeg_len, crc);

    return packet;
}

bool verifyPackage(const uint8_t *packet, size_t packet_len,
                  vision::DetectionTelemetry &out_telemetry,
                  const uint8_t *&out_jpeg_ptr, size_t &out_jpeg_len) {
    if (!packet || packet_len < HEADER_SIZE + FOOTER_SIZE) return false;
    if (std::memcmp(packet, MAGIC_BYTES.data(), MAGIC_BYTES.size()) != 0) return false;

    uint32_t payload_len = readU32LE(packet + 4);
    if (packet_len != HEADER_SIZE + payload_len + FOOTER_SIZE) return false;

    uint16_t expected_crc = readU16LE(packet + HEADER_SIZE + payload_len);
    uint16_t actual_crc   = computeCrc16(packet, HEADER_SIZE + payload_len);
    if (expected_crc != actual_crc) return false;

    out_telemetry.person_count = readU16LE(packet + 8);
    out_telemetry.face_count   = readU16LE(packet + 10);
    out_telemetry.inference_time_ms = readU16LE(packet + 12);
    out_telemetry.total_time_ms     = readU16LE(packet + 14);

    out_jpeg_ptr = packet + HEADER_SIZE;
    out_jpeg_len = payload_len;
    return true;
}

} // namespace protocol