# Đặc Tả Dự Án: Đồng Hồ Lịch Vạn Niên (Smart Wall Clock)

## 1. Tổng Quan
Dự án phát triển một thiết bị đồng hồ treo tường thông minh sử dụng vi điều khiển ESP32-S3 và màn hình 7-inch độ phân giải cao. Thiết bị hiển thị thời gian thực, lịch âm dương Việt Nam (Lịch Vạn Niên), thông tin thời tiết và trạng thái kết nối mạng.

---

## 2. Phần Cứng (Hardware Requirements)

### Bo Mạch Chính (MCU Board)
- **Model**: Sunton ESP32-S3-8048S070 (Phiên bản 7 inch).
- **MCU**: ESP32-S3-N16R8 (Dual-core 240MHz).
- **Flash**: 16MB (Quad SPI).
- **PSRAM**: 8MB (Octal SPI) - *Yêu cầu bắt buộc để chạy màn hình 800x480*.
- **Kết nối**: WiFi 2.4GHz (802.11 b/g/n).

### Màn Hình (Display)
- **Loại**: TFT LCD RGB Interface (RGB565).
- **Kích thước**: 7.0 inch.
- **Độ phân giải**: 800x480 pixels.
- **Driver**: ST7262 hoặc tương đương (tích hợp sẵn driver RGB trong chip ESP32-S3).
- **Cảm ứng**: Không sử dụng (No-Touch) hoặc Cảm ứng điện dung (GT911) nếu có (trong phiên bản này chưa dùng tới).

---

## 3. Phần Mềm (Software Specifications)

### Nền Tảng Phát Triển
- **Framework**: ESP-IDF v5.x (C/C++).
- **Thư viện Đồ họa**: LVGL v8.3.x (Light and Versatile Graphics Library).
- **Build System**: CMake / Ninja.

### Tính Năng Chính
1.  **Hiển Thị Thời Gian (Time Display)**:
    - Giờ:Phút:Giây (HH:MM:SS) font số lớn.
    - Đồng bộ tự động qua Internet (NTP Server: pool.ntp.org).
    - Múi giờ: GMT+7 (Asia/Ho_Chi_Minh).
    - Backup giờ bằng thạch anh nội (RTC) khi mất mạng tạm thời.

2.  **Lịch Vạn Niên (Perpetual Calendar)**:
    - Ngày Dương Lịch: Thứ, Ngày/Tháng/Năm.
    - Ngày Âm Lịch Việt Nam: Ngày/Tháng.
    - Can Chi: Năm (Ví dụ: Giáp Thìn), Tháng, Ngày, Giờ (Tùy chọn).
    - Thuật toán chuyển đổi Dương -> Âm chính xác (tương đương Hồ Ngọc Đức).

3.  **Thời Tiết (Weather Info)**:
    - Nguồn dữ liệu: OpenWeatherMap API (Free Tier).
    - Thông tin: Nhiệt độ, Độ ẩm, Tình trạng (Mưa/Nắng/Mây).
    - Cập nhật: Mỗi 30-60 phút.

4.  **Giao Diện (UI/UX)**:
    - Phong cách: Hiện đại (Modern Dark Theme).
    - Hiệu ứng: Mượt mà, không bị giật/xé hình (Tear-free).
    - Font chữ: Hỗ trợ tiếng Việt đầy đủ (UTF-8).

5.  **Quản Lý Kết Nối**:
    - WiFi Manager: Tự động kết nối lại khi mất sóng.
    - Smart Config / Hardcoded Credentials (Giai đoạn đầu: Hardcoded).

---

## 4. Ràng Buộc Kỹ Thuật (Constraints)
- **Bộ nhớ**: Framebuffer màn hình 800x480 chiếm khoảng 768KB (16-bit color). Cần dùng PSRAM để chứa buffer vẽ (Double Buffering đòi hỏi ~1.5MB).
- **Hiệu năng**: Tốc độ PCLK (Pixel Clock) khoảng 12-16MHz để đạt ~30 FPS mà không gây crash màn hình (do giới hạn băng thông Octal PSRAM/RGB).
- **Nguồn điện**: Cần nguồn 5V/2A ổn định. Sụt áp sẽ gây nhiễu màn hình hoặc reset ESP32.
