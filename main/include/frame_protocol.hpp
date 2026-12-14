/* This protocol is responsible to generate binary frame of view and telemetry through the USB cable */

#pragma once

#include "detection_types.hpp"
#include <cstdint>
#include <cstddef>
#include <array>
#include <vector>

namespace protocol {

constexpr std::array<uint8_t, 4> MAGIC_BYTES = {0xAA, 0x55, 0xFE, 0xED};
constexpr size_t HEADER_SIZE = 16;
constexpr size_t FOOTER_SIZE = 2;

/* The complete frame 
 * [MAGIC(4B) | LEN(4B) | PERSONS(2B) | FACES(2B) | INF_MS(2B) | TOTAL_MS(2B) | JPEG | CRC16(2B)]
 */
uint16_t computeCrc16(const uint8_t *data, size_t length);
std::vector<uint8_t> packFrame(const uint8_t *jpeg_data, size_t jpeg_length, const vision::DetectionTelemetry &telemetry);
bool verifyPackage(const uint8_t *package, size_t package_len, vision::DetectionTelemetry &telemetry, const uint8_t *&out_jpeg_ptr, size_t &out_jpeg_len);

} // namespace protocol
