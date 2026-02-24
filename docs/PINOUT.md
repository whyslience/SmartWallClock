# Sơ Đồ Chân (Pinout Configuration)

## 1. Màn Hình LCD (RGB Interface Mode)
Sử dụng driver **RGB565** (Parallel 16-bit).

| Chức Năng | Tên Pin (GPIO) | Ghi Chú |
| :--- | :--- | :--- |
| **Đèn Nền (Backlight)** | **GPIO 2** | Mức cao (HIGH) để bật sáng. Có thể dùng PWM để chỉnh độ sáng nếu cần. |
| **H-Sync (Đồng bộ ngang)** | **GPIO 39** | Tín hiệu bắt đầu dòng. |
| **V-Sync (Đồng bộ dọc)** | **GPIO 40** | Tín hiệu bắt đầu khung hình. |
| **Display Enable (DE)** | **GPIO 41** | Cho biết pixel hợp lệ (Active Display Area). |
| **Pixel Clock (PCLK)** | **GPIO 42** | Xung nhịp đồng hồ cho dữ liệu pixel (12-16MHz). |

### Kênh Màu Đỏ (Red - R0..R4)
- **R0**: GPIO 14
- **R1**: GPIO 21
- **R2**: GPIO 47
- **R3**: GPIO 48
- **R4**: GPIO 45

### Kênh Màu Xanh Lá (Green - G0..G5)
- **G0**: GPIO 9
- **G1**: GPIO 46
- **G2**: GPIO 3
- **G3**: GPIO 8
- **G4**: GPIO 16
- **G5**: GPIO 1

### Kênh Màu Xanh Dương (Blue - B0..B4)
- **B0**: GPIO 15
- **B1**: GPIO 7
- **B2**: GPIO 6
- **B3**: GPIO 5
- **B4**: GPIO 4

---

## 2. Các Kết Nối Khác

### Cảm Ứng (Touch - Nếu Dùng)
- **SDA**: GPIO 19
- **SCL**: GPIO 20
- **RST**: GPIO 38
- **INT**: *Không dùng hoặc tùy chọn* (Thường dùng ngắt GPIO).

### Thẻ Nhớ (TF Card)
- **CS**: GPIO 10
- **MOSI**: GPIO 11
- **MISO**: GPIO 13
- **SCK**: GPIO 12

### Loa (I2S Audio - Nếu Dùng)
- **BCLK**: GPIO 17
- **LRC**: GPIO 18
- **DOUT**: GPIO 19? (Trùng SDA cảm ứng, cần kiểm tra lại schematic cụ thể nếu dùng song song).

---

## 3. Cấu Hình PSRAM (Bắt Buộc)

- **Mode**: Octal SPI (OPI).
- **Speed**: 80MHz hoặc 40MHz.
- **Kích thước**: 8MB hoặc 2MB (Tùy phiên bản module ESP32-S3).
- **Chân kết nối**: Tích hợp sẵn trong module (GPIO 33-37), không cần đấu nối thêm.

**Lưu ý**: Chân GPIO 35, 36, 37 dùng cho Octal PSRAM/Flash. Nếu dùng module Octal, KHÔNG ĐƯỢC DÙNG các chân này cho mục đích khác.
