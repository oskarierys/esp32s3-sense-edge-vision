#include "overlay_render.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>

namespace vision {

namespace {

struct Glyph5x7 {
    char ch;
    uint8_t cols[5];
};

constexpr Glyph5x7 FONT_5X7[] = {
    {' ', {0x00, 0x00, 0x00, 0x00, 0x00}},
    {'%', {0x62, 0x64, 0x08, 0x13, 0x23}},
    {':', {0x00, 0x36, 0x36, 0x00, 0x00}},
    {'0', {0x3E, 0x51, 0x49, 0x45, 0x3E}},
    {'1', {0x00, 0x42, 0x7F, 0x40, 0x00}},
    {'2', {0x42, 0x61, 0x51, 0x49, 0x46}},
    {'3', {0x21, 0x41, 0x45, 0x4B, 0x31}},
    {'4', {0x18, 0x14, 0x12, 0x7F, 0x10}},
    {'5', {0x27, 0x45, 0x45, 0x45, 0x39}},
    {'6', {0x3C, 0x4A, 0x49, 0x49, 0x30}},
    {'7', {0x01, 0x71, 0x09, 0x05, 0x03}},
    {'8', {0x36, 0x49, 0x49, 0x49, 0x36}},
    {'9', {0x06, 0x49, 0x49, 0x29, 0x1E}},
    {'A', {0x7E, 0x11, 0x11, 0x11, 0x7E}},
    {'C', {0x3E, 0x41, 0x41, 0x41, 0x22}},
    {'E', {0x7F, 0x49, 0x49, 0x49, 0x41}},
    {'F', {0x7F, 0x09, 0x09, 0x09, 0x01}},
    {'I', {0x00, 0x41, 0x7F, 0x41, 0x00}},
    {'M', {0x7F, 0x02, 0x0C, 0x02, 0x7F}},
    {'N', {0x7F, 0x04, 0x08, 0x10, 0x7F}},
    {'O', {0x3E, 0x41, 0x41, 0x41, 0x3E}},
    {'P', {0x7F, 0x09, 0x09, 0x09, 0x06}},
    {'R', {0x7F, 0x09, 0x19, 0x29, 0x46}},
    {'S', {0x46, 0x49, 0x49, 0x49, 0x31}},
};

const uint8_t *findGlyph(char c) {
    for (const auto &g : FONT_5X7) {
        if (g.ch == c) return g.cols;
    }
    return FONT_5X7[0].cols;
}

} // namespace

void OverlayRender::fillBoundingBox(uint16_t *buf, int width, int height,
                               int x1, int y1, int x2, int y2, uint16_t color_be) {
    if (!buf || width <= 0 || height <= 0) return;
    x1 = std::clamp(x1, 0, width - 1);
    y1 = std::clamp(y1, 0, height - 1);
    x2 = std::clamp(x2, 0, width - 1);
    y2 = std::clamp(y2, 0, height - 1);
    if (x1 > x2 || y1 > y2) return;

    for (int y = y1; y <= y2; ++y) {
        for (int x = x1; x <= x2; ++x) {
            buf[y * width + x] = color_be;
        }
    }
}

void OverlayRender::drawBoundingBox(uint16_t *buf, int width, int height,
                               int x1, int y1, int x2, int y2,
                               uint16_t color_be, int thickness) {
    if (!buf || width <= 0 || height <= 0 || thickness <= 0) return;
    x1 = std::clamp(x1, 0, width - 1);
    y1 = std::clamp(y1, 0, height - 1);
    x2 = std::clamp(x2, 0, width - 1);
    y2 = std::clamp(y2, 0, height - 1);
    if (x1 >= x2 || y1 >= y2) return;

    for (int t = 0; t < thickness; ++t) {
        int top    = std::min(y1 + t, height - 1);
        int bottom = std::max(y2 - t, 0);
        for (int x = x1; x <= x2; ++x) {
            buf[top * width + x]    = color_be;
            buf[bottom * width + x] = color_be;
        }
        int left  = std::min(x1 + t, width - 1);
        int right = std::max(x2 - t, 0);
        for (int y = y1; y <= y2; ++y) {
            buf[y * width + left]  = color_be;
            buf[y * width + right] = color_be;
        }
    }
}

void OverlayRender::drawPoint(uint16_t *buf, int width, int height,
                                int cx, int cy, uint16_t color_be, int radius) {
    if (!buf || width <= 0 || height <= 0) return;
    for (int dy = -radius; dy <= radius; ++dy) {
        for (int dx = -radius; dx <= radius; ++dx) {
            int px = cx + dx;
            int py = cy + dy;
            if (px >= 0 && px < width && py >= 0 && py < height) {
                buf[py * width + px] = color_be;
            }
        }
    }
}

void OverlayRender::drawText(uint16_t *buf, int width, int height,
                               int x, int y, const char *text,
                               uint16_t fg_be, uint16_t bg_be) {
    if (!buf || !text) return;
    int len = static_cast<int>(std::strlen(text));
    if (len == 0) return;

    fillBoundingBox(buf, width, height, x, y, x + len * 6 + 2, y + 9, bg_be);

    int cursor_x = x + 1;
    for (int i = 0; i < len; ++i) {
        const uint8_t *cols = findGlyph(text[i]);
        for (int col = 0; col < 5; ++col) {
            uint8_t bits = cols[col];
            for (int row = 0; row < 7; ++row) {
                if (bits & (1 << row)) {
                    int px = cursor_x + col;
                    int py = y + 1 + row;
                    if (px >= 0 && px < width && py >= 0 && py < height) {
                        buf[py * width + px] = fg_be;
                    }
                }
            }
        }
        cursor_x += 6;
    }
}

void OverlayRender::renderDetectedObjects(uint16_t *buf, int width, int height,
                                       const DetectionResult &detections) {
    char label[32];

    for (const auto &p : detections.person) {
        drawBoundingBox(buf, width, height, p.x1, p.y1, p.x2, p.y2, COLOR_GREEN, 2);
        std::snprintf(label, sizeof(label), "PERSON %d%%", static_cast<int>(p.score * 100.0f));
        int ly = (p.y1 >= 12) ? (p.y1 - 11) : (p.y1 + 2);
        drawText(buf, width, height, p.x1, ly, label, COLOR_BLACK, COLOR_GREEN);
    }

    for (const auto &f : detections.face) {
        drawBoundingBox(buf, width, height, f.box.x1, f.box.y1, f.box.x2, f.box.y2, COLOR_CYAN, 2);
        if (f.has_keypoints) {
            for (size_t i = 0; i < f.keypoints.size(); i += 2) {
                drawPoint(buf, width, height, f.keypoints[i], f.keypoints[i + 1], COLOR_RED, 2);
            }
        }
        std::snprintf(label, sizeof(label), "FACE %d%%", static_cast<int>(f.box.score * 100.0f));
        int ly = (f.box.y1 >= 12) ? (f.box.y1 - 11) : (f.box.y1 + 2);
        drawText(buf, width, height, f.box.x1, ly, label, COLOR_BLACK, COLOR_CYAN);
    }

    char hud[48];
    std::snprintf(hud, sizeof(hud), "INF:%uMS P:%u F:%u",
                  static_cast<unsigned>(detections.inference_time_ms),
                  static_cast<unsigned>(detections.person.size()),
                  static_cast<unsigned>(detections.face.size()));
    drawText(buf, width, height, 4, 4, hud, COLOR_YELLOW, COLOR_BLACK);
}

} // namespace vision