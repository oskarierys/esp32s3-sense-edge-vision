#include "edge_detector.hpp"
#include "esp_timer.h"
#include <algorithm>

namespace vision {

EdgeDetector::EdgeDetector(float person_threshold, float face_threshold)
    : m_person_threshold(person_threshold),
      m_face_threshold(face_threshold),
      pedestrian_detector_(std::make_unique<PedestrianDetect>()),
      human_face_detector_(std::make_unique<HumanFaceDetect>()) {}

DetectionResult EdgeDetector::detect(uint8_t *rgb565be_buf, int width, int height) {
    DetectionResult out;
    if (!rgb565be_buf || width <= 0 || height <= 0) return out;

    dl::image::img_t img = {
        .data     = rgb565be_buf,
        .width    = static_cast<uint16_t>(width),
        .height   = static_cast<uint16_t>(height),
        .pix_type = dl::image::DL_IMAGE_PIX_TYPE_RGB565BE,
    };

    int64_t t0 = esp_timer_get_time();
    auto &persons = pedestrian_detector_->run(img);
    auto &faces   = human_face_detector_->run(img);
    out.inference_time_ms = static_cast<uint32_t>((esp_timer_get_time() - t0) / 1000);

    for (const auto &p : persons) {
        if (p.box.size() < 4 || p.score < m_person_threshold) continue;
        out.person.push_back({p.box[0], p.box[1], p.box[2], p.box[3], p.score});
    }

    for (const auto &f : faces) {
        if (f.box.size() < 4 || f.score < m_face_threshold) continue;
        FaceDetection fd;
        fd.box = {f.box[0], f.box[1], f.box[2], f.box[3], f.score};
        if (f.keypoint.size() >= 10) {
            fd.has_keypoints = true;
            std::copy_n(f.keypoint.begin(), 10, fd.keypoints.begin());
        }
        out.face.push_back(fd);
    }

    return out;
}

} // namespace vision