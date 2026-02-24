# Hướng Dẫn Phát Triển Dự Án (Contribution Guide)

Chào mừng bạn tham gia phát triển dự án Smart Wall Clock! 🚀
Tài liệu này giúp bạn hiểu quy trình làm việc (workflow), cấu trúc mã nguồn, và các tiêu chuẩn coding.

---

## 1. Môi Trường Phát Triển (Development Setup)

### Yêu Cầu
- **OS**: Windows 10/11, Linux (Ubuntu 20.04+), hoặc macOS.
- **IDE**: VS Code (Khuyên dùng) + Extension `Espressif IDF`.
- **SDK**: ESP-IDF v5.0 trở lên (Khuyến nghị v5.1.x hoặc v5.2.x).
- **Phần Cứng**: Sunton ESP32-S3-8048S070 (7 inch).

### Cài Đặt
1.  **Clone dự án**:
    ```bash
    git clone https://github.com/your-repo/smart-wall-clock.git
    cd smart-wall-clock
    ```
2.  **Cài đặt ESP-IDF Extension (VS Code)**:
    - Bấm `F1` -> Gõ `ESP-IDF: Configure ESP-IDF Extension` -> Chọn `Express` -> Cài đặt.
3.  **Mở dự án**: File -> Open Folder -> Chọn thư mục dự án.

---

## 2. Quy Trình Làm Việc (Workflow)

### A. Quy Trình Cập Nhật Cấu Hình (Configuration)
Khi thay đổi phần cứng (ví dụ: đổi loại màn hình, chip PSRAM), bạn cần cập nhật `sdkconfig`.

**Bước 1: Chỉnh sửa `sdkconfig.defaults`**
- File này chứa các thiết lập "cứng" (Hard-coded) quan trọng như: Chế độ Flash (DIO/QIO), Tần số PSRAM (40/80MHz), Driver màn hình.
- **KHÔNG** sửa trực tiếp `sdkconfig` vì nó sẽ bị ghi đè. Hãy sửa `sdkconfig.defaults`.

**Bước 2: Xóa cấu hình cũ & Build lại**
```bash
idf.py fullclean  # Xóa sạch bản build cũ
idf.py build      # Build lại từ đầu để áp dụng defaults mới
```

### B. Quy Trình Viết Code (Coding)
1.  **Chức năng mới**: Tạo file `.c/.h` trong thư mục `components/`. Ví dụ: `components/weather/weather.c`.
2.  **Logic chính**: Viết trong `main/main.cpp`. Giữ `app_main` gọn gàng, tách logic ra các hàm/module riêng.
3.  **Giao diện (UI)**:
    - Dùng **SquareLine Studio** (nếu có) để export UI ra `components/ui/`.
    - Hoặc viết code LVGL thủ công trong `components/ui/ui.c`.

### C. Quy Trình Kiểm Thử (Testing) - Thủ Công
Hiện tại dự án chưa có Unit Test tự động. Quy trình test thủ công như sau:
1.  **Build**: Đảm bảo không có lỗi (Error) và cảnh báo (Warning) nghiêm trọng.
2.  **Flash**: Nạp code xuống mạch thật.
3.  **Monitor**: Theo dõi log qua cổng Serial.
    ```bash
    idf.py -p COMx monitor
    ```
    - **Quan sát Log**: Tìm dòng `I (xxx) main: ...` để xem trạng thái khởi động.
    - **Check Lỗi**: Nếu thấy `Guru Meditation Error` hoặc `Backtrace`, hãy copy đoạn đó để debug.

---

## 3. Cấu Trúc Dự Án (Project Structure)

```
SmartWallClock/
├── main/
│   ├── main.cpp             # Điểm khởi chạy (Entry point), logic chính
│   ├── CMakeLists.txt       # Cấu hình build cho thư mục main
│   └── Kconfig.projbuild    # (Tùy chọn) Cấu hình menuconfig riêng
├── components/              # Thư mục chứa các module con
│   ├── ui/                  # Giao diện LVGL (Generated hoặc tự viết)
│   ├── weather/             # Xử lý API thời tiết (HTTP Client)
│   ├── time_sync/           # Đồng bộ giờ NTP
│   └── lunar/               # Lịch Âm logic
├── docs/                    # Tài liệu hướng dẫn (Bạn đang đọc cái này)
├── sdkconfig.defaults       # Cấu hình mặc định cho chip/bo mạch
├── partitions.csv           # Phân vùng bộ nhớ (NVS, App, Spiffs...)
└── README.md                # Giới thiệu chung dự án
```

---

## 4. Troubleshooting (Gỡ Lỗi Thường Gặp)

### Lỗi: `fatal error: esp_lcd_panel_rgb.h: No such file or directory`
- **Nguyên nhân**: Driver màn hình chưa được bật trong cấu hình.
- **Khắc phục**:
  1. Mở `sdkconfig.defaults`, thêm dòng: `CONFIG_ESP_LCD_RGB_PANEL=y`
  2. Chạy `idf.py fullclean` rồi `idf.py build`.

### Lỗi: `Guru Meditation Error: Core 1 panic'ed (LoadProhibited)`
- **Nguyên nhân**: Truy cập vào con trỏ NULL hoặc vùng nhớ chưa cấp phát.
- **Khắc phục**: Kiểm tra các biến `lv_obj_t*` xem đã khởi tạo chưa trước khi dùng.

### Lỗi: Boot Loop (Khởi động lại liên tục)
- **Nguyên nhân**: Cấu hình PSRAM sai (Octal vs Quad) hoặc Flash Mode sai (QIO vs DIO).
- **Khắc phục**: Hạ cấu hình xuống mức an toàn trong `sdkconfig.defaults`: `CONFIG_SPIRAM_MODE_QUAD=y`, `CONFIG_ESPTOOLPY_FLASHMODE_DIO=y`.
