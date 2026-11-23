# Hướng dẫn sử dụng & Tùy biến (User Guide)

Tài liệu này hướng dẫn cách cấu hình, sử dụng tính năng tương tác (Interactive Mode), và tùy biến giao diện hình nền HTML.

---

## 1. Điều khiển Chế độ Tương tác (Interactive Controls)

Bạn có thể chuyển đổi giữa **Chế độ Desktop bình thường (chuột xuyên qua)** và **Chế độ Tương tác (click vào web)** bằng 2 cách:

### 1.1. Bằng phím tắt (Khuyên dùng)
- **`SUPER + ALT + W`**: Bật hoặc Tắt nhanh chế độ tương tác.
- Hệ thống sẽ hiển thị thông báo popup trên màn hình:
  - 🔔 *Tương tác: BẬT (Interactive ON)*
  - 🔔 *Tương tác: TẮT (Passthrough)*

### 1.2. Bằng dòng lệnh CLI
```bash
# Lật trạng thái tương tác của màn hình HDMI-A-1:
omarchy-html-wallpaper toggle

# Xem trạng thái hiện tại dạng JSON:
omarchy-html-wallpaper status

# Tải lại cấu hình sau khi sửa file html-backgrounds.json:
omarchy-html-wallpaper reload
```

---

## 2. Cấu hình gán màn hình & Vùng tương tác (`html-backgrounds.json`)

Mở file cấu hình tại: `~/.config/omarchy/html-backgrounds.json`

### 2.1. Cấu hình cơ bản (Tương tác toàn màn hình hoặc Pass-through)
```json
{
  "monitors": {
    "HDMI-A-1": {
      "url": "file:///home/tuzy/.config/omarchy/wallpapers/hdmi.html",
      "interactive": false,
      "regions": []
    }
  }
}
```
- `interactive`: `true` (mặc định bật tương tác khi khởi động) hoặc `false` (mặc định chuột xuyên qua).
- `regions`: Để `[]` nếu muốn cho phép tương tác trên toàn bộ màn hình khi ở chế độ interactive.

### 2.2. Cấu hình Vùng chọn tương tác (Selective Region Masking)
Nếu bạn chỉ muốn click chuột vào một widget cụ thể (ví dụ: một thẻ đồng hồ ở giữa màn hình từ tọa độ x=700, y=300, rộng=520, cao=380):
```json
{
  "monitors": {
    "HDMI-A-1": {
      "url": "file:///home/tuzy/.config/omarchy/wallpapers/hdmi.html",
      "interactive": true,
      "regions": [
        {
          "x": 700,
          "y": 300,
          "width": 520,
          "height": 380
        }
      ]
    }
  }
}
```
*Lợi ích*: Khi bật tương tác, chỉ khu vực tọa độ trên mới bắt chuột (click nút, nhập ô text). Toàn bộ vùng màn hình còn lại vẫn là desktop bình thường!

---

## 3. Quản lý dịch vụ với Systemd

| Thao tác | Lệnh thực hiện |
| :--- | :--- |
| **Kiểm tra trạng thái** | `systemctl --user status omarchy-html-wallpaper` |
| **Khởi động lại** | `systemctl --user restart omarchy-html-wallpaper` |
| **Tạm dừng** | `systemctl --user stop omarchy-html-wallpaper` |
| **Xem logs thời gian thực** | `journalctl --user -u omarchy-html-wallpaper -f` |

---

## 4. Tùy biến trang HTML mẫu (`hdmi.html`)

File mẫu tại `~/.config/omarchy/wallpapers/hdmi.html` đã được tích hợp sẵn:
- **Đồng hồ thời gian thực** cập nhật từng giây.
- **Nút bấm đếm số lần click**: Click để tăng bộ đếm nhằm kiểm tra tính năng tương tác.
- **Ô nhập ghi chú nhanh (Quick Note)**: Tự động lưu nội dung bạn gõ vào `localStorage` của trình duyệt.
- **Hiệu ứng hạt Canvas mượt mà**: Tự động co giãn theo độ phân giải màn hình.
