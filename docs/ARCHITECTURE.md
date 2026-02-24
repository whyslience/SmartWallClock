# Kiến Trúc Hệ Thống (Software Architecture)

## 1. Cấu Trúc Tổng Quan (High-Level Design)
Dự án được chia thành các tầng phần mềm (Layers) độc lập để dễ dàng bảo trì và mở rộng.

*   **Tầng Ứng Dụng (Application)**
    *   **Giao Diện Chính (UI)**: Hiển thị thời gian/ngày tháng lên màn hình.
    *   **Logic (Business Logic)**: Xử lý dữ liệu (Tính ngày dương -> âm, kiểm tra thời tiết).
    *   **Quản Lý Trạng Thái**: Lưu trạng thái WiFi (NVS), Cài đặt người dùng.

*   **Tầng Dịch Vụ (Service Layer)**
    *   **LVGL Manager**: Quản lý vòng lặp vẽ đồ họa (UI Loop).
    *   **Network Manager**: Tự động kết nối WiFi, SNTP Time Sync.
    *   **Task Manager**: Tạo các Task độc lập (UI Task, Network Task, Sensor Task).

*   **Tầng Phần Cứng (HAL - Hardware Abstraction Layer)**
    *   **Display Driver**: Điều khiển LCD qua giao tiếp RGB Parallel (ESP-LCD).
    *   **Touch Driver**: Điều khiển cảm ứng (I2C) - *Tạm thời chưa dùng*.
    *   **Peripherals**: Time (RTC), WiFi, GPIO (Nút bấm, Đèn nền).

---

## 2. Mô-Đun Chi Tiết (Detailed Modules)

### 2.1. Module Giao Diện (UI - LVGL v8)
- **File chính**: `ui.c`, `ui.h`, `style.c`.
- **Thành phần**:
    - **Header**: Thanh trạng thái (WiFi Icon, Pin Icon).
    - **Clock Core**: Đồng hồ số lớn (Digital Clock).
    - **Calendar**: Lịch tháng thu nhỏ (Grid View).
    - **Info Panel**: Thông tin thời tiết, Ngày Âm Lịch.
- **Cơ chế**: Dùng `lv_timer` để cập nhật giây, phút, giờ mà không block CPU.

### 2.2. Module Kết Nối (Connectivity)
- **WiFi Station**: Chế độ máy trạm (STA) kết nối router, IP tĩnh (mặc định DHCP).
- **SNTP Client**: Đồng bộ giờ chuẩn quốc tế (NTP) từ `pool.ntp.org`.
- **HTTP Client**: Gửi yêu cầu GET lấy dữ liệu thời tiết (JSON).

### 2.3. Module Lịch Việt (Lunar Calendar)
- **Logic**: Chuyển đổi Ngày Dương -> Ngày Âm dựa trên thuật toán tính toạ độ mặt trăng/mặt trời.
- **Data**: Cấu trúc dữ liệu `LunarDate { day, month, year, leap, can, chi }`.
- **API**: `Solar2Lunar(dd, mm, yyyy) -> LunarDate`.

---

## 3. Luồng Kiểm Soát (Control Flow)

1.  **Khởi Động (Boot)**:
    - Nạp `nvs_flash` -> Khởi tạo WiFi -> Khởi tạo màn hình LCD -> Khởi tạo LVGL.
    - Hiển thị màn hình chờ "Connecting...".

2.  **Vòng Lặp Chính (Main Loop)**:
    - Task 1 (Core 1): `lv_timer_handler()` (Vẽ giao diện, ~5-10ms mỗi lần).
    - Task 2 (Core 0): `network_task` (Kiểm tra kết nối, update thời tiết mỗi 30 phút).

3.  **Xử Lý Sự Kiện (Events)**:
    - **Mất WiFi**: Icon WiFi đổi màu đỏ -> Tự động thử lại sau 30s.
    - **Đồng Bộ Giờ**: Khi có mạng -> Update RTC -> Thông báo "Synced".

---

## 4. Sơ Đồ Quy Trình (Process Diagram)
*(Bạn có thể vẽ sơ đồ khối sau nếu cần)*

```mermaid
graph TD
    A[Start] --> B[Init Hardware & Drivers]
    B --> C[Init LVGL UI]
    C --> D{WiFi Connected?}
    D -- Yes --> E[Sync NTP Time]
    D -- No --> F[Wait/Retry]
    E --> G[Update RTC]
    G --> H[Main Loop UI Update]
    H --> I[Check Weather (Periodically)]
    I --> H
```
