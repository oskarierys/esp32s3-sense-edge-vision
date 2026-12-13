/* Here we create the data structures for detection results */

#pragma once

#include <array>
#include <cstdint>
#include <vector> 

namespace vision {

struct BoundingBox {
    int x1;
    int y1;
    int x2;
    int y2;
    float score = 0.0f;
};

struct FaceDetection {
    BoundingBox box;
    bool has_keypoints = false;
    std::array<int, 10> keypoints{}; /* 5 keypoints cooridinates (x, y) - Left eye, right eye, nose, left mouth, right mouth */
};

struct DetectionResult {
    std::vector<BoundingBox> person;
    std::vector<FaceDetection> face;
    uint32_t inference_time_ms = 0;
};

struct DetectionTelemetry {
    uint16_t person_count = 0;
    uint16_t face_count = 0;
    uint16_t inference_time_ms = 0;
    uint16_t total_time_ms = 0;
};

} // namespace vision
