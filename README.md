# Omarchy HTML Wallpaper Engine

A lightweight, native Wayland Layer Shell wallpaper engine that renders interactive or animated HTML/CSS/JavaScript pages independently per monitor on **Omarchy Linux (Hyprland / Wayland)**.

Một công cụ hiển thị hình nền định dạng HTML độc lập cho từng màn hình (như `HDMI-A-1`), tích hợp mượt mà với môi trường Omarchy Linux (Hyprland / Wayland).

---

## ✨ Tính năng nổi bật (Features)

- 🖥️ **Độc lập từng màn hình (Per-Monitor)**: Cho phép chỉ định trang HTML cụ thể cho màn hình phụ (`HDMI-A-1`), trong khi màn hình chính (`eDP-1`) vẫn hiển thị hình nền tĩnh/theme của Omarchy như bình thường.
- 🖱️ **Không cướp chuột / phím (Pass-through Input)**: Sử dụng kỹ thuật input mask rỗng của Wayland. Mọi cú click, rê chuột, thao tác kéo thả trên desktop hoạt động 100% tự nhiên.
- 🚀 **Hiệu năng cao & Native Wayland**: Tận dụng `LayerShellQt` (`wlr-layer-shell-v1`) đưa trang web vào `LayerBottom` (ngay trên hình nền và dưới tất cả các cửa sổ).
- 🔌 **Hotplug Support**: Tự động nhận diện khi cắm hoặc rút dây màn hình HDMI.
- ⚙️ **Quản lý tiện lợi**: Tích hợp sẵn `systemd --user` service và file cấu hình JSON đơn giản.

---

## 📦 Cài đặt (Installation)

### 1. Yêu cầu hệ thống:
- Hệ điều hành: Arch Linux / Omarchy
- Gói đã cài: `qt6-webengine`, `layer-shell-qt`, `qmake6`, `g++`, `make`

### 2. Thực thi cài đặt tự động:
Chạy script cài đặt kèm theo repo:
```bash
git clone https://github.com/your-username/omarchy-html-wallpaper.git # hoặc thư mục hiện tại
cd omarchy-html-wallpaper
./install.sh
```

Script sẽ tự động:
1. Biên dịch binary `omarchy-html-wallpaper`.
2. Cài đặt vào `~/.local/bin/`.
3. Tạo sẵn cấu hình mẫu và trang HTML tại `~/.config/omarchy/`.
4. Kích hoạt dịch vụ `systemd --user`.

---

## 🚀 Sử dụng & Cấu hình (Usage)

Cấu hình màn hình tại `~/.config/omarchy/html-backgrounds.json`:
```json
{
  "monitors": {
    "HDMI-A-1": {
      "url": "file:///home/tuzy/.config/omarchy/wallpapers/hdmi.html"
    }
  }
}
```

Sau khi sửa file HTML hoặc file cấu hình, chỉ cần chạy:
```bash
systemctl --user restart omarchy-html-wallpaper
```

---

## 📚 Tài liệu chi tiết (Documentation)

- 📖 [Tài liệu Kiến trúc & Lập trình (docs/ARCHITECTURE.md)](docs/ARCHITECTURE.md): Phân tích chi tiết về Wayland Layer Shell, QtWebEngine, Input Masking và vòng đời monitor.
- 📝 [Hướng dẫn sử dụng & Tùy biến (docs/USER_GUIDE.md)](docs/USER_GUIDE.md): Hướng dẫn thiết kế HTML wallpaper tối ưu và các lệnh quản lý dịch vụ.

---

## 🗑️ Gỡ cài đặt (Uninstallation)

```bash
cd omarchy-html-wallpaper
./uninstall.sh
```

---

## 📄 Bản quyền (License)
Phát hành theo giấy phép MIT. Tương thích hoàn toàn với hệ sinh thái Omarchy Linux.
