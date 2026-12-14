#include "frame_protocol.hpp"
#include "overlay_render.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>

void testRgb565ByteSwap() {
    // Pure red in RGB565 is 0xF800; in Big-Endian byte order it must be 0x00F8
    constexpr uint16_t red_be = vision::toRgb565BE(255, 0, 0);
    assert(red_be == 0x00F8);
}

void testOverlayClippingAndDrawing() {
    constexpr int W = 64;
    constexpr int H = 48;
    std::vector<uint16_t> framebuffer(W * H, vision::OverlayRender::COLOR_BLACK);

    vision::DetectionResult res;
    res.inference_time_ms = 42;
    // Intentionally exceed buffer bounds to test clipping and prevent out-of-bounds access
    res.person.push_back({-10, -5, 75, 60, 0.88f});

    vision::FaceDetection face;
    face.box = {12, 16, 36, 40, 0.94f};
    face.has_keypoints = true;
    face.keypoints = {18, 22, 30, 22, 24, 28, 19, 34, 29, 34};
    res.face.push_back(face);

    vision::OverlayRender::renderDetectedObjects(framebuffer.data(), W, H, res);

    // Verify clipped person bounding box edges at corners (0, 0) and (W-1, H-1)
    assert(framebuffer[0] == vision::OverlayRender::COLOR_GREEN);
    assert(framebuffer[(H - 1) * W + (W - 1)] == vision::OverlayRender::COLOR_GREEN);
    // Verify nose keypoint at (24, 28)
    assert(framebuffer[28 * W + 24] == vision::OverlayRender::COLOR_RED);
}

void testUsbProtocolRoundtripAndCrc() {
    std::vector<uint8_t> fake_jpeg = {0xFF, 0xD8, 0x11, 0x22, 0x33, 0xFF, 0xD9};
    vision::DetectionTelemetry tx_tel = {2, 1, 38, 54};

    auto packet = protocol::packFrame(fake_jpeg.data(), fake_jpeg.size(), tx_tel);
    assert(packet.size() == protocol::HEADER_SIZE + fake_jpeg.size() + protocol::FOOTER_SIZE);

    vision::DetectionTelemetry rx_tel{};
    const uint8_t *rx_jpg = nullptr;
    size_t rx_len = 0;

    bool valid = protocol::verifyPackage(packet.data(), packet.size(), rx_tel, rx_jpg, rx_len);
    assert(valid);
    assert(rx_len == fake_jpeg.size());
    assert(std::memcmp(rx_jpg, fake_jpeg.data(), rx_len) == 0);
    assert(rx_tel.person_count == 2);
    assert(rx_tel.face_count == 1);
    assert(rx_tel.inference_time_ms == 38);
    assert(rx_tel.total_time_ms == 54);

    // Simulate single-byte corruption during USB transfer — CRC must reject the packet
    packet[protocol::HEADER_SIZE + 2] ^= 0xFF;
    assert(!protocol::verifyPackage(packet.data(), packet.size(), rx_tel, rx_jpg, rx_len));
}

int main() {
    testRgb565ByteSwap();
    testOverlayClippingAndDrawing();
    testUsbProtocolRoundtripAndCrc();
    std::printf("[PASS] All unit tests passed!\n");
    return 0;
}
