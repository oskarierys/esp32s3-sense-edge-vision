/* Overlay rendering class for visualizing detection results */

#pragma once

#include "detection_types.hpp"
#include <cstdint>

namespace vision {

inline constexpr uint16_t toRgb565BE(uint8_t r, uint8_t g, uint8_t b) {
    uint16_t rgb565 = static_cast<uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));

    return static_cast<uint16_t>((rgb565 >> 8) | (rgb565 << 8)); /* Swap bytes for little-endian */
}

class OverlayRender {
public:
    static constexpr uint16_t COLOR_GREEN = vision::toRgb565BE(0, 230, 64);
    static constexpr uint16_t COLOR_CYAN = vision::toRgb565BE(0, 220, 255);
    static constexpr uint16_t COLOR_RED = vision::toRgb565BE(255, 40, 40);
    static constexpr uint16_t COLOR_YELLOW = vision::toRgb565BE(255, 230, 0);
    static constexpr uint16_t COLOR_BLACK = vision::toRgb565BE(0, 0, 0);

    static void drawBoundingBox(uint16_t *buf, int width, int height, int x1, int y1, int x2, int y2, uint16_t color, int thickness = 2);
    static void fillBoundingBox(uint16_t *buf, int width, int height, int x1, int y1, int x2, int y2, uint16_t color);
    static void drawPoint(uint16_t *buf, int width, int height, int px, int py, uint16_t color, int radius = 2);
    static void drawText(uint16_t *buf, int width, int height, int x, int y, const char *text, uint16_t foreground_color, uint16_t background_color);
    static void renderDetectedObjects(uint16_t *buf, int width, int height, const DetectionResult &detections);
};

}
