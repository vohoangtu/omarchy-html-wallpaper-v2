# Tài liệu Lập trình & Kiến trúc Hệ thống (Architecture Document)

Tài liệu này giải thích chi tiết về mặt kỹ thuật, kiến trúc và quyết định thiết kế của **`omarchy-html-wallpaper`** trên môi trường Wayland / Hyprland.

---

## 1. Bài toán kỹ thuật

Trên các hệ thống Linux hiện đại dùng Wayland (đặc biệt là compositor Hyprland), việc đặt một trang web làm hình nền (wallpaper) đối mặt với 3 thách thức lớn:
1. **Quản lý phân tầng (Layering Model)**: Wayland không có khái niệm cửa sổ "nằm dưới cùng" giống như X11 `_NET_WM_WINDOW_TYPE_DESKTOP`. Mọi bề mặt muốn làm nền phải sử dụng giao thức **`wlr-layer-shell-v1`**.
2. **Khởi tạo Web Engine**: Các web engine hiện đại (Chromium base qua `QtWebEngine`) yêu cầu phải có `argc` và `argv` hợp lệ để thiết lập `base::CommandLine`. Nếu nạp động vào một tiến trình không khởi tạo đúng (như Quickshell), engine sẽ gây lỗi `FATAL: Argument list is empty`.
3. **Trong suốt về mặt nhập liệu (Input Pass-through)**: Một trang web bình thường sẽ chiếm quyền chuột (click, scroll) và phím. Để sử dụng desktop như bình thường, cửa sổ phải trở nên "vô hình" trước các sự kiện pointer và bàn phím của Wayland compositor.

---

## 2. Kiến trúc giải pháp

```
┌─────────────────────────────────────────────────────────────┐
│                      HYPRLAND COMPOSITOR                    │
├─────────────────────────────────────────────────────────────┤
│  Layer Overlay    (Lock screen, modal dialogs)              │
├─────────────────────────────────────────────────────────────┤
│  Layer Top        (Omarchy status bar, dock, toasts)        │
├─────────────────────────────────────────────────────────────┤
│  Toplevel Windows (Terminal, Browser, VS Code, Apps...)     │
├─────────────────────────────────────────────────────────────┤
│  ★ Layer Bottom ★  ==> [omarchy-html-wallpaper on HDMI-A-1] │
│                    - WebEngineView render HTML              │
│                    - Input Region = empty (Pass-through)    │
├─────────────────────────────────────────────────────────────┤
│  Layer Background ==> [omarchy-shell static wallpaper]      │
│                    (Màn hình eDP-1, laptop display)         │
└─────────────────────────────────────────────────────────────┘
```

### 2.1. Lựa chọn tầng hiển thị: Tại sao là `LayerBottom`?
Giao thức `wlr-layer-shell` định nghĩa 4 tầng:
- `LayerBackground` (0): Nơi các trình quản lý nền mặc định (như `omarchy-shell` hay `swaybg`) đang vẽ ảnh tĩnh của theme.
- `LayerBottom` (1): Tầng nằm **ngay trên** `LayerBackground` nhưng **nằm dưới** tất cả các cửa sổ thông thường (`toplevel`).

Bằng cách đưa `omarchy-html-wallpaper` vào `LayerBottom` trên monitor `HDMI-A-1`:
- Trang HTML sẽ phủ lên trên hình nền tĩnh của `omarchy-shell` trên `HDMI-A-1`.
- Các cửa sổ ứng dụng khác khi mở trên `HDMI-A-1` vẫn đè lên trang web bình thường.
- Không cần phải tắt hay can thiệp vào `omarchy-shell` trên các màn hình khác (như `eDP-1`).

### 2.2. Kỹ thuật Input Pass-through (Click chuột xuyên qua)
Trong Wayland, compositor xác định cửa sổ nào nhận chuột dựa vào **Input Region**.
Trong Qt / LayerShellQt:
```cpp
// Đặt vùng nhận chuột thành rỗng (empty QRegion)
view->setMask(QRegion());
```
Khi compositor nhận được bề mặt có input region rỗng, nó sẽ bỏ qua bề mặt này khi phát hiện va chạm con trỏ (pointer hit-test) và chuyển tiếp sự kiện click, kéo, cuộn xuống lớp bên dưới hoặc xử lý các phím tắt/cử chỉ của Hyprland.

Kết hợp với:
```cpp
lsw->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
```
Cửa sổ sẽ hoàn toàn không nhận phím, không chiếm focus, biến trang web thành một "bức ảnh nền sống" thực thụ.

### 2.3. Quản lý vòng đời màn hình (Multi-monitor Lifecycle)
Trình quản lý `WallpaperManager` trong `src/main.cpp`:
- Sử dụng tín hiệu `QGuiApplication::screenAdded` và `screenRemoved`.
- Khi cắm thêm màn hình `HDMI-A-1` (hotplug), engine tự động phát hiện và sinh một `QQuickView` mới gắn vào màn hình đó.
- Khi rút dây màn hình, engine thu hồi bộ nhớ và hủy `QQuickView` tương ứng để giải phóng RAM và GPU texture.

---

## 3. Cấu trúc mã nguồn

- **`src/main.cpp`**: 
  - Khởi tạo `QtWebEngineQuick::initialize()`.
  - Đọc file JSON cấu hình `~/.config/omarchy/html-backgrounds.json`.
  - Thiết lập thuộc tính `LayerShellQt::Window` (anchors, scope, screen, layer).
  - Gán `view->setMask(QRegion())`.
- **`src/wallpaper.qml`**:
  - Khởi tạo component `WebEngineView`.
  - Bật cấu hình `localContentCanAccessFileUrls` và `localContentCanAccessRemoteUrls`.
  - Tắt thanh cuộn (`showScrollBars: false`) và đặt nền trong suốt (`backgroundColor: "transparent"`).
- **`wallpaper.pro`**:
  - File định nghĩa build của qmake6, liên kết thư viện `LayerShellQtInterface` và module `webenginequick`.
