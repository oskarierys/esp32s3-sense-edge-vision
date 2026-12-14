# XIAO ESP32S3 Sense — Edge AI Person & Face Detection

Real-time **on-device** person and face detection written in **C++ (ESP-IDF)** for the **Seeed Studio XIAO ESP32S3 Sense**. Inference and 2D bounding-box rendering run locally on the microcontroller; the PC acts strictly as a viewer receiving annotated JPEG frames over **USB-C** or **Wi-Fi**.

## Key Features

- **100% On-Device Inference (`ESP-DL`):** Runs quantized `INT8` models (`PedestrianDetect` and `HumanFaceDetect`) accelerated by Xtensa LX7 SIMD instructions and 8 MB Octal PSRAM.
- **Local Overlay Rendering (`OverlayRender`):** Draws bounding boxes, confidence scores, 5 facial keypoints, and an inference latency HUD directly into the `RGB565BE` framebuffer in PSRAM prior to JPEG encoding.
- **Dual Transport Layer (`IStreamTransport`):**
  - **USB-C (`UsbSerialStream`):** Custom binary framing (`MAGIC` + telemetry header + JPEG payload + `CRC-16/CCITT`) over native USB Serial/JTAG.
  - **Wi-Fi (`WifiServer`):** Embedded HTTP server streaming `multipart/x-mixed-replace` MJPEG (`/stream`) and a standalone web preview (`/`).
- **Modular C++ & Host Unit Tests:** Separated into `include/` and `src/` with RAII DMA frame guards (`CameraDriver::FrameGuard`), cross-platform PC unit tests (`CMake` + `CMakePresets.json` + `CTest`), and a Python/OpenCV telemetry GUI.

## Processing Pipeline

```text
OV2640/OV3660 Camera (QVGA 320x240, RGB565BE in PSRAM)
        │
        ▼
vision::EdgeDetector          (PedestrianDetect + HumanFaceDetect via ESP-DL)
        │
        ▼
vision::OverlayRender         (Boxes, 5 face keypoints, labels & HUD in-place)
        │
        ▼
frame2jpg() + FrameGuard::release()
        │
        ├──► transport::UsbSerialStream ──► USB-C binary stream ──► gui/viewer_gui.py
        └──► transport::WifiServer      ──► HTTP MJPEG /stream  ──► Browser or gui/viewer_gui.py
```

## Hardware Requirements

- **Seeed Studio XIAO ESP32S3 Sense** (with the OV2640/OV3660 camera expansion board firmly seated on the B2B connector)
- **External u.FL antenna** connected to the board (required for stable Wi-Fi streaming)
- **USB-C data cable** (power + flashing + USB streaming)

### XIAO ESP32S3 Sense Pin Mapping (`main/include/app_config.hpp`)

| Function | GPIO | Function | GPIO |
| :--- | :---: | :--- | :---: |
| `XCLK` | `10` | `D7` (Y9) / `D6` (Y8) | `48` / `11` |
| `SIOD` (SDA) / `SIOC` (SCL) | `40` / `39` | `D5` (Y7) / `D4` (Y6) | `12` / `14` |
| `VSYNC` / `HREF` / `PCLK` | `38` / `47` / `13` | `D3` (Y5) / `D2` (Y4) | `16` / `18` |
| `STATUS_LED` (active-low) | `21` | `D1` (Y3) / `D0` (Y2) | `17` / `15` |

## Repository Structure

```text
esp32s3-sense-edge-vision/
├── CMakeLists.txt                     # Top-level ESP-IDF project configuration
├── sdkconfig.defaults                 # ESP32-S3, 240 MHz, 8 MB Flash, Octal PSRAM (80 MHz), 16 KB main stack
├── partitions.csv                     # Custom partition table (6 MB factory app for firmware + .rodata AI models)
├── main/
│   ├── CMakeLists.txt                 # Component registration & ESP-IDF dependencies
│   ├── idf_component.yml              # esp32-camera, pedestrian_detect, human_face_detect
│   ├── include/
│   │   ├── app_config.hpp             # Transport selection, Wi-Fi credentials, thresholds, GPIO map
│   │   ├── camera_driver.hpp          # Camera init & RAII FrameGuard
│   │   ├── detection_types.hpp        # BoundingBox, FaceDetection, DetectionResult, DetectionTelemetry
│   │   ├── edge_detector.hpp          # ESP-DL wrapper for PedestrianDetect + HumanFaceDetect
│   │   ├── frame_protocol.hpp         # Binary USB frame packing & CRC-16/CCITT verification
│   │   ├── overlay_render.hpp         # RGB565BE drawing helpers & 5x7 bitmap font renderer
│   │   ├── stream_transport.hpp       # Abstract IStreamTransport interface
│   │   ├── usb_serial_stream.hpp      # USB Serial/JTAG binary transport
│   │   └── wifi_server.hpp            # Wi-Fi STA + HTTP MJPEG server
│   └── src/
│       ├── main.cpp                   # Application entry point (app_main)
│       ├── camera_driver.cpp
│       ├── edge_detector.cpp
│       ├── frame_protocol.cpp
│       ├── overlay_renderer.cpp
│       ├── usb_serial_stream.cpp
│       └── wifi_server.cpp
├── tests/
│   ├── CMakeLists.txt                 # Standalone host unit test build
│   ├── CMakePresets.json              # Ready-to-use presets (mingw, msvc, ninja, unix)
│   └── test_edge_vision.cpp           # RGB565 byte-swap, overlay clipping & USB CRC-16 roundtrip tests
└── gui/
    ├── requirements.txt               # opencv-python, numpy, pyserial
    └── viewer_gui.py                  # Desktop telemetry & live video dashboard (USB & Wi-Fi)
```

## Prerequisites

- **ESP-IDF `>= 5.3`** (verified with ESP-IDF `v6.1.1`)
- **Python `>= 3.9`** (for the desktop GUI viewer)
- **CMake `>= 3.21` + C++17 compiler** (`g++`/MinGW, MSVC, or Clang — only needed to run native PC unit tests)

## Configuration

Edit `main/include/app_config.hpp` before building:

```cpp
// Choose TransportType::USBCable (default) or TransportType::WiFi
constexpr TransportType transport_type = TransportType::USBCable;

// Required only when using TransportType::WiFi (2.4 GHz network)
constexpr const char *WIFI_SSID     = "YOUR_WIFI_SSID";
constexpr const char *WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

constexpr float PERSON_SCORE_THRESHOLD = 0.5f;
constexpr float FACE_SCORE_THRESHOLD   = 0.5f;
constexpr int   JPEG_QUALITY           = 80;
```

Hardware and memory defaults are preconfigured in `sdkconfig.defaults` and `partitions.csv`:

- **Target:** `esp32s3`, CPU clocked at **240 MHz**
- **Memory:** **8 MB Flash**, **8 MB Octal PSRAM @ 80 MHz**, **16 KB** `app_main` task stack
- **Partitions (`partitions.csv`):** `nvs` (24 KB), `phy_init` (4 KB), `factory` (**6 MB** — comfortably fits the ~2.5 MB firmware binary containing both `.rodata` INT8 AI models)

## Building & Flashing Firmware

Open an **ESP-IDF Terminal** (*ESP-IDF PowerShell* from the Start Menu, `ESP-IDF: Open ESP-IDF Terminal` in VS Code, or source `export.sh` on Linux/macOS):

```powershell
# 1. Configure target (downloads ESP-DL, esp32-camera & models on first run)
idf.py set-target esp32s3

# 2. Build firmware
idf.py build

# 3. Flash to XIAO ESP32S3 Sense (replace COM8 with your board's port, e.g. /dev/ttyACM0 on Linux)
idf.py -p COM8 flash
```

After flashing completes, press the **`R` (RESET)** button on the board.

- **USB mode (`USBCable`):** Do **not** open `idf.py monitor` or another serial terminal on the same port — the board streams raw binary frames over USB Serial/JTAG (`ESP_LOG_NONE`).
- **Wi-Fi mode (`WiFi`):** Open `idf.py -p COM8 monitor` once to see the assigned IP address (`Stream ready: http://<IP>/stream`).

## Running the PC Viewer (`gui/viewer_gui.py`)

Install Python dependencies once:

```powershell
python -m pip install -r gui/requirements.txt
```

### USB-C Mode (Default)

```powershell
# Windows
python gui/viewer_gui.py --mode usb --port COM8

# Linux / macOS
python gui/viewer_gui.py --mode usb --port /dev/ttyACM0
```

### Wi-Fi Mode

Open `http://<ESP32_IP>/` directly in any web browser, or launch the OpenCV dashboard:

```powershell
python gui/viewer_gui.py --mode wifi --url http://<ESP32_IP>/stream
```

**Viewer controls:** press **`S`** to save a PNG snapshot (`capture_<timestamp>.png`), **`Q`** or **`Esc`** to exit.

## USB Binary Frame Protocol

Every frame sent by `UsbSerialStream` is packed by `protocol::packFrame` and verified by `protocol::verifyPackage` (and `gui/viewer_gui.py`) using the following little-endian wire format:

| Offset | Size | Field | Description |
| :---: | :---: | :--- | :--- |
| `0` | 4 B | `MAGIC` | Sync bytes: `0xAA 0x55 0xFE 0xED` |
| `4` | 4 B | `LEN` | JPEG payload length in bytes (`uint32_t`, LE) |
| `8` | 2 B | `PERSONS` | Detected person count (`uint16_t`, LE) |
| `10` | 2 B | `FACES` | Detected face count (`uint16_t`, LE) |
| `12` | 2 B | `INF_MS` | On-device AI inference time in ms (`uint16_t`, LE) |
| `14` | 2 B | `TOTAL_MS` | End-to-end frame cycle time in ms (`uint16_t`, LE) |
| `16` | `LEN` B | `JPEG` | Annotated JPEG image bytes |
| `16 + LEN` | 2 B | `CRC16` | `CRC-16/CCITT-FALSE` (init `0xFFFF`, poly `0x1021`) over bytes `0 .. 16+LEN-1` (`uint16_t`, LE) |

## Host Unit Tests (`tests/`)

The portable modules (`overlay_renderer.cpp` and `frame_protocol.cpp`) can be compiled and tested natively on a PC without ESP-IDF or hardware connected. Cross-platform presets are defined in `tests/CMakePresets.json`:

```powershell
cd tests
cmake --list-presets        # Lists presets supported on your OS
cmake --preset mingw        # Choose: mingw | msvc | ninja | unix
cmake --build --preset mingw
ctest --preset mingw
```

| Preset | Environment |
| :--- | :--- |
| `mingw` | Windows with MinGW (`g++` + `mingw32-make`) |
| `msvc` | Windows with Visual Studio |
| `ninja` | Windows / Linux / macOS with Ninja |
| `unix` | Linux / macOS with Unix Makefiles |

## Troubleshooting

- **`ninja: error: '/human_face_detect_msr_s8_v1.espdl' missing`:**
  The project was configured for the default `esp32` target instead of `esp32s3`. Remove stale build artifacts and reconfigure explicitly:
  ```powershell
  Remove-Item -Recurse -Force build, sdkconfig -ErrorAction SilentlyContinue
  Remove-Item Env:\IDF_TARGET -ErrorAction SilentlyContinue
  idf.py set-target esp32s3
  idf.py build
  ```
- **XIAO ESP32S3 does not appear as a COM port or flashing fails to connect:**
  Unplug USB-C → hold **`B` (BOOT)** → plug in USB-C → release **`B`** after ~1 s. The board enters ROM download mode; flash again and press **`R` (RESET)** afterwards.
- **`Access is denied` / `could not open port` on `COMx`:**
  Close any serial monitor holding the port (e.g., `idf.py monitor`, VS Code Serial Monitor, nRF Serial Terminal) before flashing or running `viewer_gui.py`.
- **`nmake` not found when running `cmake` in `tests/`:**
  Use one of the presets from `tests/CMakePresets.json` (e.g., `cmake --preset mingw`) instead of bare `cmake -B build`.
