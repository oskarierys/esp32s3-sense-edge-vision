# XIAO ESP32S3 Sense — Edge AI Person & Face Detection

Real-time **on-device** person and face detection written in **C++ (ESP-IDF)** for the **Seeed Studio XIAO ESP32S3 Sense**. Inference and 2D bounding-box rendering run locally on the microcontroller; the PC acts strictly as a viewer receiving annotated JPEG frames over **USB-C** or **Wi-Fi**.

## Key Features

- **100% On-Device Inference (`ESP-DL`):** Runs quantized `INT8` models (`PedestrianDetect` and `HumanFaceDetect`) accelerated by Xtensa LX7 SIMD instructions and 8 MB Octal PSRAM.
- **Local Overlay Rendering:** Draws bounding boxes, confidence scores, 5 facial keypoints, and inference latency HUD directly into the `RGB565BE` framebuffer in PSRAM prior to JPEG encoding.
- **Dual Transport Layer:**
  - **USB-C (`UsbSerialStream`):** Custom binary framing (`MAGIC` + telemetry header + JPEG payload + `CRC-16/CCITT`) over USB Serial/JTAG.
  - **Wi-Fi (`WifiMjpegServer`):** Embedded HTTP server streaming `multipart/x-mixed-replace` MJPEG (`/stream`) and a web preview (`/`).
- **Modular C++ & Host Unit Tests:** Separated into `include/` and `src/` with RAII DMA frame guards, native PC unit tests (`CMake` + `CTest`), and a Python/OpenCV telemetry GUI.

## Hardware Requirements

- **Seeed Studio XIAO ESP32S3 Sense** (with the OV2640/OV3660 camera expansion board seated on the B2B connector)
- **External u.FL antenna** connected to the board (required for stable Wi-Fi streaming)
- **USB-C data cable** (power + flashing + USB streaming)

## Repository Structure

```text
xiao_s3_edge_vision/
├── CMakeLists.txt              # Top-level ESP-IDF project configuration
├── sdkconfig.defaults          # Octal PSRAM (80 MHz), 8 MB Flash, Large App partition
├── main/
│   ├── CMakeLists.txt
│   ├── idf_component.yml       # esp32-camera, pedestrian_detect, human_face_detect
│   ├── include/                # Public headers (config, detector, renderer, transports)
│   └── src/                    # C++ implementation files
├── tests/                      # Native PC unit tests (overlay clipping & CRC-16 protocol)
└── pc_gui/                     # Python/OpenCV desktop dashboard (USB & Wi-Fi)
