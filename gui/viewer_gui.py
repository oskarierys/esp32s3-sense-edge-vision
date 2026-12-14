import argparse
import struct
import time
import cv2
import numpy as np
import serial

MAGIC = b"\xAA\x55\xFE\xED"
HEADER_SIZE = 16
FOOTER_SIZE = 2


def crc16_ccitt(data: bytes) -> int:
    crc = 0xFFFF
    for b in data:
        crc ^= b << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if (crc & 0x8000) else (crc << 1) & 0xFFFF
    return crc


def render_dashboard(frame_bgr: np.ndarray, mode_label: str, stats: dict, pc_fps: float) -> np.ndarray:
    h, w, _ = frame_bgr.shape
    scale = 2 if w <= 320 else 1
    video = cv2.resize(frame_bgr, (w * scale, h * scale), interpolation=cv2.INTER_LINEAR)
    vh, vw, _ = video.shape

    panel_w = 270
    canvas = np.full((max(vh, 480), vw + panel_w, 3), (24, 28, 36), dtype=np.uint8)
    canvas[:vh, :vw] = video

    x0 = vw + 18
    cv2.putText(canvas, "XIAO ESP32-S3 EDGE AI", (x0, 36), cv2.FONT_HERSHEY_SIMPLEX, 0.62, (0, 230, 118), 2)
    cv2.line(canvas, (x0, 48), (vw + panel_w - 18, 48), (60, 70, 85), 1)

    rows = [
        ("Transport:", mode_label, (200, 210, 225)),
        ("PC Stream FPS:", f"{pc_fps:.1f} FPS", (0, 220, 255)),
        ("ESP32 Inferencja:", f"{stats['inf_ms']} ms", (255, 230, 0)),
        ("Cykl calkowity:", f"{stats['total_ms']} ms", (200, 210, 225)),
        ("Wykryte osoby:", str(stats["persons"]), (0, 230, 64)),
        ("Wykryte twarze:", str(stats["faces"]), (0, 220, 255)),
    ]

    y = 85
    for title, val, color in rows:
        cv2.putText(canvas, title, (x0, y), cv2.FONT_HERSHEY_SIMPLEX, 0.52, (150, 160, 175), 1)
        cv2.putText(canvas, val, (x0, y + 24), cv2.FONT_HERSHEY_SIMPLEX, 0.72, color, 2)
        y += 62

    cv2.putText(canvas, "[S] Zapisz klatke PNG", (x0, canvas.shape[0] - 42),
                cv2.FONT_HERSHEY_SIMPLEX, 0.48, (140, 150, 165), 1)
    cv2.putText(canvas, "[Q] Wyjscie", (x0, canvas.shape[0] - 18),
                cv2.FONT_HERSHEY_SIMPLEX, 0.48, (140, 150, 165), 1)
    return canvas


def run_usb_viewer(port: str):
    ser = serial.Serial(port, baudrate=921600, timeout=0.2)
    buf = bytearray()
    last_t = time.time()
    fps = 0.0

    while True:
        chunk = ser.read(4096)
        if chunk:
            buf.extend(chunk)

        idx = buf.find(MAGIC)
        if idx == -1:
            if len(buf) > 4:
                del buf[:-4]
            continue
        if idx > 0:
            del buf[:idx]

        if len(buf) < HEADER_SIZE:
            continue

        payload_len, persons, faces, inf_ms, total_ms = struct.unpack("<IHHHH", buf[4:HEADER_SIZE])
        full_len = HEADER_SIZE + payload_len + FOOTER_SIZE
        if payload_len > 200_000:
            del buf[:4]
            continue
        if len(buf) < full_len:
            continue

        packet = bytes(buf[:full_len])
        del buf[:full_len]

        rx_crc, = struct.unpack("<H", packet[-FOOTER_SIZE:])
        if crc16_ccitt(packet[:-FOOTER_SIZE]) != rx_crc:
            continue

        jpg_bytes = np.frombuffer(packet[HEADER_SIZE:-FOOTER_SIZE], dtype=np.uint8)
        frame = cv2.imdecode(jpg_bytes, cv2.IMREAD_COLOR)
        if frame is None:
            continue

        now = time.time()
        dt = now - last_t
        if dt > 0:
            fps = 0.85 * fps + 0.15 * (1.0 / dt)
        last_t = now

        stats = {"persons": persons, "faces": faces, "inf_ms": inf_ms, "total_ms": total_ms}
        gui = render_dashboard(frame, f"USB ({port})", stats, fps)
        cv2.imshow("Edge AI Vision GUI", gui)

        key = cv2.waitKey(1) & 0xFF
        if key in (ord("q"), 27):
            break
        elif key == ord("s"):
            cv2.imwrite(f"capture_{int(time.time())}.png", gui)


def run_wifi_viewer(url: str):
    cap = cv2.VideoCapture(url)
    last_t = time.time()
    fps = 0.0

    while True:
        ok, frame = cap.read()
        if not ok:
            time.sleep(0.05)
            continue

        now = time.time()
        dt = now - last_t
        if dt > 0:
            fps = 0.85 * fps + 0.15 * (1.0 / dt)
        last_t = now

        stats = {"persons": "-", "faces": "-", "inf_ms": "na HUD", "total_ms": "-"}
        gui = render_dashboard(frame, "Wi-Fi MJPEG", stats, fps)
        cv2.imshow("Edge AI Vision GUI", gui)

        key = cv2.waitKey(1) & 0xFF
        if key in (ord("q"), 27):
            break
        elif key == ord("s"):
            cv2.imwrite(f"capture_{int(time.time())}.png", gui)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--mode", choices=["usb", "wifi"], default="usb")
    parser.add_argument("--port", default="/dev/ttyACM0", help="Port szeregowy np. COM3 lub /dev/ttyACM0")
    parser.add_argument("--url", default="http://192.168.1.100/stream", help="Adres strumienia Wi-Fi")
    args = parser.parse_args()

    if args.mode == "usb":
        run_usb_viewer(args.port)
    else:
        run_wifi_viewer(args.url)
    cv2.destroyAllWindows()