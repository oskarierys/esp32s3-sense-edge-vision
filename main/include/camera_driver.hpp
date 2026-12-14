#pragma once

#include "esp_camera.h"
#include "esp_err.h"

namespace hw {

class CameraDriver {
public:
    /* RAII guard - if out of scope release DMA */
    class FrameGuard {
    public:
        explicit FrameGuard(camera_fb_t *fb) : m_fb(fb) {}
        ~FrameGuard() { release(); }

        FrameGuard(const FrameGuard &) = delete;
        FrameGuard &operator=(const FrameGuard &) = delete;

        camera_fb_t *get() const { return m_fb; }
        camera_fb_t *operator->() const { return m_fb; }
        explicit operator bool() const { return m_fb != nullptr; }

        void release() {
            if (m_fb != nullptr) {
                esp_camera_fb_return(m_fb);
                m_fb = nullptr;
            }
        }

    private:
        camera_fb_t *m_fb = nullptr;
    };

    esp_err_t init(framesize_t frame_size = FRAMESIZE_QVGA);
    FrameGuard captureFrame();
};

} // namespace hw
