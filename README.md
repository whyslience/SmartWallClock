# Đồng Hồ Lịch Vạn Niên Thông Minh (Smart Wall Clock)

Dự án mã nguồn mở biến bo mạch **Sunton 7-inch ESP32-S3** thành một chiếc đồng hồ treo tường thông minh, hiển thị đầy đủ ngày giờ, lịch âm dương và trạng thái kết nối mạng theo phong cách hiện đại.

---

## 🚀 Tính Năng Chính

*   **Hiển thị Giờ Lớn**: Đồng hồ số (HH:mm:ss) rõ ràng, dễ nhìn từ xa.
*   **Lịch Vạn Niên**: Bao gồm Ngày Dương Lịch và Ngày Âm Lịch Việt Nam (Có Can Chi: Giáp Thìn, Ất Tỵ...).
*   **Tự Động Đồng Bộ**: Cập nhật giờ chuẩn quốc tế qua Internet (NTP Server), không cần chỉnh tay.
*   **Giao Diện Hiện Đại**: Tông màu tối (Dark Theme) sang trọng, tiết kiệm điện và dịu mắt vào ban đêm.
*   **Trạng Thái Mạng**: Hiển thị kết nối WiFi và địa chỉ IP.

---

## 🛠️ Yêu Cầu Phần Cứng

1.  **Bo mạch**: Sunton ESP32-S3 7-inch (Mã: **ESP32-8048S070**).
    *   *Phiên bản*: No-Touch (Không cảm ứng) hoặc Capacitive Touch (Cảm ứng điện dung).
    *   *Lưu ý*: Chip ESP32-S3 cần có PSRAM (Bộ nhớ mở rộng) để chạy màn hình độ phân giải cao 800x480.
2.  **Cáp kết nối**: USB Type-C (loại tốt, truyền dữ liệu được).
3.  **Nguồn điện**: Củ sạc USB 5V (tối thiểu 2A để màn hình không bị nháy).

---

## ⚙️ Hướng Dẫn Cài Đặt (Dành cho Người Mới)

### Bước 1: Chuẩn Bị Môi Trường
Bạn cần cài đặt **ESP-IDF** (v5.0 trở lên) và **VS Code** trên máy tính.

### Bước 2: Cấu Hình WiFi
Hiện tại, tên WiFi và Mật khẩu được cài đặt trực tiếp trong mã nguồn.
1.  Mở file: `main/main.cpp`.
2.  Tìm đến dòng khoảng **65-66** (hoặc tìm chữ `WIFI_SSID`):
    ```cpp
    #define WIFI_SSID      "Ten_WiFi_Cua_Ban"
    #define WIFI_PASS      "Mat_Khau_WiFi"
    ```
3.  Sửa lại thành tên và mật khẩu WiFi nhà bạn. Lưu file (Ctrl+S).

### Bước 3: Nạp Chương Trình (Flash)
1.  Kết nối bo mạch vào máy tính qua cổng USB (Cổng ghi chữ **USB**, không phải cổng UART nếu có 2 cổng).
2.  Mở Terminal trong VS Code.
3.  Chạy lệnh sau để biên dịch và nạp (thay `COMx` bằng cổng COM của bạn, ví dụ `COM3`, `COM5`...):
    ```bash
    idf.py build
    idf.py -p COM3 flash monitor
    ```
4.  *Nếu không biết cổng COM*: Trên Windows, chuột phải `Start` -> `Device Manager` -> `Ports (COM & LPT)` để xem.

---

## 📺 Hướng Dẫn Sử Dụng
*   **Khởi động**: Sau khi nạp xong hoặc cắm nguồn, màn hình sẽ sáng lên và hiển thị logo hoặc thông báo "Connecting WiFi...".
*   **Kết nối**: Trong vòng 10-30 giây, đồng hồ sẽ tự kết nối WiFi và cập nhật giờ chính xác.
*   **Vận hành**: Đồng hồ hoạt động 24/7. Nếu mất điện, khi có điện lại nó sẽ tự động kết nối và chỉnh lại giờ (không cần pin CMOS).

---

## ❓ Xử Lý Sự Cố Thường Gặp

| Vấn đề | Nguyên nhân & Cách khắc phục |
| :--- | :--- |
| **Màn hình đen thui** | 1. Chưa cài driver màn hình đúng (kiểm tra `sdkconfig`).<br>2. Nguồn yếu (thử củ sạc khác hoặc cổng USB khác).<br>3. Chưa nạp code thành công (xem log lỗi). |
| **Màn hình bị nháy/nhiễu** | 1. Cấu hình PSRAM sai (Octal/Quad). <br>2. Nguồn điện không đủ ổn định (dây cáp dỏm). |
| **Không kết nối được WiFi** | 1. Sai tên/mật khẩu (kiểm tra lại `main.cpp`).<br>2. WiFi 5GHz (ESP32 chỉ hỗ trợ 2.4GHz). |
| **Giờ bị sai** | Kiểm tra múi giờ (Timezone). Mặc định là **GMT+7** (Việt Nam/Bangkok). |

---

## 👨‍💻 Thông Số Kỹ Thuật (Dành cho Dev)
*   **Framework**: ESP-IDF v5.x
*   **Thư viện đồ họa**: LVGL 8.3.x
*   **Độ phân giải**: 800 x 480 px
*   **Cơ chế hiển thị**: RGB Interface + Dot Clock 16MHz + Double Buffering (trong PSRAM/SRAM).
*   **Bộ nhớ**: Cần tối thiểu 8MB PSRAM (Octal) hoặc 2MB (Quad) nhưng hiệu năng thấp hơn.
