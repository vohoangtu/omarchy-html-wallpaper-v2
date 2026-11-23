# Hướng dẫn sử dụng & Tùy biến (User Guide)

Tài liệu này hướng dẫn cách cấu hình, tạo trang HTML wallpaper mới và quản lý dịch vụ **`omarchy-html-wallpaper`**.

---

## 1. Cấu trúc thư mục người dùng

Sau khi cài đặt, hệ thống sẽ sử dụng các đường dẫn sau:
```
~/.config/omarchy/
├── html-backgrounds.json      # File ánh xạ màn hình -> URL/File HTML
└── wallpapers/
    └── hdmi.html              # Trang HTML wallpaper mặc định
~/.local/bin/
└── omarchy-html-wallpaper     # Binary thực thi
~/.config/systemd/user/
└── omarchy-html-wallpaper.service # File dịch vụ chạy nền
```

---

## 2. Cấu hình gán màn hình (`html-backgrounds.json`)

Mở file `~/.config/omarchy/html-backgrounds.json`:
```json
{
  "monitors": {
    "HDMI-A-1": {
      "url": "file:///home/tuzy/.config/omarchy/wallpapers/hdmi.html"
    }
  }
}
```

### Các trường hợp cấu hình:
1. **Dùng file HTML nội bộ khác**:
   ```json
   "HDMI-A-1": {
     "url": "file:///home/tuzy/MyProjects/dashboard/index.html"
   }
   ```
2. **Dùng trang web online**:
   ```json
   "HDMI-A-1": {
     "url": "https://webrender.example.com/ambient"
   }
   ```
3. **Thêm màn hình khác (ví dụ: DP-1)**:
   ```json
   {
     "monitors": {
       "HDMI-A-1": {
         "url": "file:///home/tuzy/.config/omarchy/wallpapers/hdmi.html"
       },
       "DP-1": {
         "url": "file:///home/tuzy/.config/omarchy/wallpapers/secondary.html"
       }
     }
   }
   ```

*Lưu ý: Màn hình nào không được liệt kê trong file JSON này sẽ tiếp tục sử dụng hình nền mặc định của Omarchy.*

Sau khi sửa file JSON, khởi động lại dịch vụ:
```bash
systemctl --user restart omarchy-html-wallpaper
```

---

## 3. Hướng dẫn thiết kế HTML Wallpaper tối ưu

Để trang HTML chạy mượt mà, đẹp mắt và tiết kiệm điện:

### 3.1. Thiết lập CSS căn bản
```css
* {
  margin: 0;
  padding: 0;
  box-sizing: border-box;
  user-select: none; /* Tránh bôi đen văn bản khi click */
}
body {
  width: 100vw;
  height: 100vh;
  overflow: hidden; /* Tuyệt đối không để hiện thanh cuộn */
  background: #0f172a; /* Màu nền dự phòng */
}
```

### 3.2. Hiệu năng & Hoạt ảnh
- **Sử dụng `requestAnimationFrame`**: Luôn sử dụng `requestAnimationFrame` thay vì `setInterval` cho các hoạt ảnh canvas hoặc CSS transforms.
- **Tối ưu GPU**: Sử dụng các thuộc tính có tăng tốc phần cứng như `transform: translate3d(...)`, `opacity`. Tránh thay đổi `top`, `left`, `width`, `height` liên tục.
- **Tiết kiệm tài nguyên**: Hạn chế số lượng particle canvas dưới 100 điểm để giảm tải cho GPU khi chạy nền.

---

## 4. Quản lý dịch vụ bằng Systemd

| Tác vụ | Lệnh |
| :--- | :--- |
| **Kiểm tra trạng thái** | `systemctl --user status omarchy-html-wallpaper` |
| **Khởi động lại (Reload)** | `systemctl --user restart omarchy-html-wallpaper` |
| **Tạm dừng** | `systemctl --user stop omarchy-html-wallpaper` |
| **Xem nhật ký log** | `journalctl --user -u omarchy-html-wallpaper -f` |
