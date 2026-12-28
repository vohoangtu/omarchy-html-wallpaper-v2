# Omarchy HTML Wallpaper Engine

A lightweight, native Wayland Layer Shell wallpaper engine that renders interactive or animated HTML/CSS/JavaScript pages independently per monitor on **Omarchy Linux (Hyprland / Wayland)**.

Một công cụ hiển thị hình nền định dạng HTML độc lập cho từng màn hình (như `HDMI-A-1`), tích hợp mượt mà với môi trường Omarchy Linux (Hyprland / Wayland).

> 🔖 Đây là **phiên bản 2**. Phiên bản 01 (đã lưu trữ, chỉ đọc): [vohoangtu/omarchy-html-wallpaper](https://github.com/vohoangtu/omarchy-html-wallpaper).

---

## ✨ Tính năng nổi bật (Features)

- 🖥️ **Độc lập từng màn hình (Per-Monitor)**: Cho phép chỉ định trang HTML cụ thể cho màn hình phụ (`HDMI-A-1`), trong khi màn hình chính (`eDP-1`) vẫn hiển thị hình nền tĩnh/theme của Omarchy như bình thường.
- 🎯 **Kiến trúc Tương tác Hợp nhất (Unified Interactive Architecture)**:
  - **Chế độ Mặc định (Passthrough)**: Chuột click xuyên qua 100% như desktop bình thường.
  - **Phím tắt chuyển đổi tức thì (`SUPER + ALT + W`)**: Bật / Tắt nhận tương tác chuột ngay lập tức mà không cần reload trang.
  - **Tương tác theo vùng (Selective Region Masking)**: Hỗ trợ chỉ định tọa độ các ô widget nhận chuột trong file JSON, các vùng còn lại vẫn là desktop.
  - **Bàn phím thông minh (`OnDemand`)**: Tự động nhận phím khi bấm vào ô input và trả lại phím cho hệ thống khi click ra ngoài.
- 🚀 **Hiệu năng cao & Native Wayland**: Tận dụng `LayerShellQt` (`wlr-layer-shell-v1`) đưa trang web vào `LayerBottom` (ngay trên hình nền và dưới tất cả các cửa sổ).
- 🎛️ **Giao diện và widget**: Chuyển giữa các giao diện đã lưu trong bảng **Chỉnh sửa**, thêm hoặc ẩn widget, kéo thả và tự sắp xếp trên wallpaper mẫu.
- 📊 **Tình trạng máy tính**: Xem mức sử dụng CPU, RAM, phân vùng hệ thống và nhiệt độ CPU trong một widget cập nhật tự động.
- 🔌 **Hotplug Support**: Tự động nhận diện khi cắm hoặc rút dây màn hình HDMI.
- ⚙️ **Quản lý tiện lợi**: Tích hợp sẵn `systemd --user` service và IPC socket điều khiển nhanh.

---

## ⌨️ Phím tắt & Lệnh điều khiển (Controls)

| Thao tác | Phím tắt / Lệnh | Mô tả |
| :--- | :--- | :--- |
| **Bật / Tắt Tương tác** | `SUPER + ALT + W` | Lật trạng thái nhận chuột trên màn hình HTML wallpaper |
| **CLI Toggle** | `omarchy-html-wallpaper toggle` | Lệnh tương đương phím tắt |
| **Mở / Đóng bảng Chỉnh sửa** | `SUPER + ALT + E` | Mở bảng và bật nhận chuột; bấm lại để đóng và trả về trạng thái trước đó |
| **CLI Edit** | `omarchy-html-wallpaper edit [màn_hình]` | Lệnh tương đương phím tắt |
| **CLI Status** | `omarchy-html-wallpaper status` | Xem trạng thái các màn hình dạng JSON |
| **CLI Reload** | `omarchy-html-wallpaper reload` | Nạp lại file `html-backgrounds.json` |

---

## 📦 Cài đặt (Installation)

```bash
git clone https://github.com/vohoangtu/omarchy-html-wallpaper-v2.git omarchy-html-wallpaper
cd omarchy-html-wallpaper
./install.sh
```

Script cũng thêm phím tắt `SUPER + ALT + W` và `SUPER + ALT + E` vào `~/.config/hypr/bindings.lua` nếu tổ hợp đó chưa được gán trong file. `./uninstall.sh` sẽ gỡ các dòng này.

### Kiểm thử (Test)

```bash
bash tests/keybinding_test.sh
```

---

## 📚 Tài liệu chi tiết (Documentation)

- 📖 [Tài liệu Kiến trúc & Lập trình (docs/ARCHITECTURE.md)](docs/ARCHITECTURE.md): Phân tích chi tiết về Wayland Layer Shell, QtWebEngine, Dynamic Input Masking và IPC.
- 📝 [Hướng dẫn sử dụng & Tùy biến (docs/USER_GUIDE.md)](docs/USER_GUIDE.md): Hướng dẫn cấu hình vùng chọn tọa độ và thiết kế web wallpaper.

---

## 🗑️ Gỡ cài đặt (Uninstallation)

```bash
cd omarchy-html-wallpaper
./uninstall.sh
```

---

## 📄 Bản quyền (License)
Phát hành theo giấy phép MIT. Tương thích hoàn toàn với hệ sinh thái Omarchy Linux.
