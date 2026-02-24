# Thiết Kế Giao Diện Người Dùng (UI Design)

## 1. Bố Cục Tổng Quan (Grid Layout)
Màn hình 800x480 pixel được chia thành 2 cột chính.

- **Thanh Trạng Thái (Header)**: Cao 40px, chạy ngang toàn bộ màn hình.
- **Cột Trái (Left Panel)**: Rộng 480px (60%), chứa Đồng Hồ Số & Lịch Dương.
- **Cột Phải (Right Panel)**: Rộng 320px (40%), chứa 2 Widget (Thời Tiết & Lịch Âm).

```text
+-----------------------------------------------------------------------+
|  [WIFI ICON Level]     IP: 192.168.1.10        [NHÀ: 26°C - 50%]      | 
+-----------------------------------------------------------------------+
|                                   |                                   |
|   +---------------------------+   |   +---------------------------+   |
|   |                           |   |   |  THỜI TIẾT (Ngoài Trời)   |   |
|   |      10 : 30 : 45         |   |   |                           |   |
|   |                           |   |   |   [ICON MÂY MƯA]          |   |
|   |                           |   |   |   28°C  -  Kim Chung      |   |
|   |   (Font Roboto: 140px)    |   |   |   Ẩm: 65% | Gió: 3m/s     |   |
|   |                           |   |   +---------------------------+   |
|   |  -----------------------  |   |                                   |
|   |                           |   |   +---------------------------+   |
|   |  Thứ Hai                  |   |   |  ÂM LỊCH (Lunar)          |   |
|   |  10 Tháng 02, 2026        |   |   |                           |   |
|   |                           |   |   |   Tết Nguyên Đán          |   |
|   |  (Font: 40px - Trắng)     |   |   |   01 / 01  (Màu Vàng)     |   |
|   |                           |   |   |   Giáp Thìn               |   |
|   +---------------------------+   |   +---------------------------+   |
|                                   |                                   |
+-----------------------------------------------------------------------+
```

---

## 2. Chi Tiết Thành Phần (UI Components)

### A. Thanh Trạng Thái (Top Bar)
- **Màu nền**: Đen trong suốt (Opacity 80%) hoặc Gradient nhẹ.
- **WiFi Icon**: Hiển thị mức sóng (3 vạch). Đổi màu đỏ khi mất mạng.
- **IP Addr**: Font nhỏ (16px), màu xám (`#AAAAAA`).
- **Cảm biến Trong Nhà (Optional)**: Nếu có cảm biến DHT11/22 gắn ngoài, hiển thị nhiệt độ phòng tại đây.

### B. Đồng Hồ Lớn (Left Panel - Main)
- **Time**: Font số cực lớn (**Roboto-Bold 140px**). Màu trắng sáng (`#FFFFFF`) hoặc Cyan (`#00FFFF`).
- **Separator**: Đường kẻ ngang mỏng phân cách giờ và ngày.
- **Date**:
    - **Thứ**: Font to (40px, Bold).
    - **Ngày/Tháng/Năm**: Font vừa (32px, Regular).
    - **Alignment**: Canh giữa hoặc canh trái (40px margin).

### C. Widget Thời Tiết (Right Panel - Top)
- **Container**: Bo góc (Radius 10px), nền đen mờ (`bg_opa_50`).
- **Icon**: Icon thời tiết 64px (Mây, Mưa, Nắng...).
- **Nhiệt độ**: Font to (48px). Màu theo nhiệt độ (nóng đỏ, lạnh xanh).
- **Vị trí**: "Kim Chung" (hoặc tên xã/huyện từ API).
- **Chi tiết**: Độ ẩm, Tốc độ gió (Font nhỏ 20px).

### D. Widget Lịch Âm (Right Panel - Bottom)
- **Container**: Bo góc 10px, viền màu Vàng (`#FFD700`).
- **Sự kiện**: Tên ngày lễ (VD: "Tết Nguyên Đán", "Rằm Tháng Giêng"). Màu đỏ/hồng.
- **Ngày/Tháng**: Font số to (48px), màu Vàng kim (`#FFD700`).
- **Can Chi**: Font chữ Hán-Việt (30px), ví dụ "Giáp Thìn".

---

## 3. Màu Sắc & Font Chữ (Theme)

### Palette Màu (Dark Mode)
- **Background**: Gradient Đen -> Xám Đậm (`#000000` -> `#1A1A1A`).
- **Primary Text**: Trắng (`#FFFFFF`).
- **Secondary Text**: Xám Bạc (`#B0B0B0`).
- **Accent Color 1 (Clock)**: Cyan (`#00E5FF`).
- **Accent Color 2 (Lunar)**: Gold (`#FFD700`).
- **Alert Color**: Red (`#FF5252`).

### Typography (Font)
- Sử dụng Font **Roboto** hoặc **Montserrat** (Hỗ trợ tiếng Việt đầy đủ).
- Các size cần thiết: 16, 20, 24, 32, 40, 48, 60, 140 px.
