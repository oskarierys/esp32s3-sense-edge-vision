#pragma once

#include "detection_types.hpp"
#include "pedestrian_detect.hpp"
#include "human_face_detect.hpp"

#include <cstdint>
#include <memory>

namespace vision {

class EdgeDetector {
public:
    EdgeDetector(float person_threshold, float face_threshold);
    DetectionResult detect(const uint8_t *image_data, int width, int height);

private:
    float m_person_threshold;
    float m_face_threshold;
    std::unique_ptr<PedestrianDetect> pedestrian_detector_;
    std::unique_ptr<HumanFaceDetect> human_face_detector_;
};

} // namespace vision
