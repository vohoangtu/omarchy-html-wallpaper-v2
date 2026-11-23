# Tài liệu Lập trình & Kiến trúc Hệ thống (Architecture Document)

Tài liệu này giải thích chi tiết về mặt kỹ thuật, kiến trúc và quyết định thiết kế của **`omarchy-html-wallpaper`** trên môi trường Wayland / Hyprland.

---

## 1. Bài toán kỹ thuật & Thách thức

Trên các hệ thống Linux hiện đại dùng Wayland (đặc biệt là compositor Hyprland), việc đặt một trang web làm hình nền (wallpaper) đối mặt với 3 thách thức lớn:
1. **Quản lý phân tầng (Layering Model)**: Wayland không có khái niệm cửa sổ "nằm dưới cùng" giống như X11 `_NET_WM_WINDOW_TYPE_DESKTOP`. Mọi bề mặt muốn làm nền phải sử dụng giao thức **`wlr-layer-shell-v1`**.
2. **Khởi tạo Web Engine**: Các web engine hiện đại (Chromium base qua `QtWebEngine`) yêu cầu phải có `argc` và `argv` hợp lệ để thiết lập `base::CommandLine`. Nếu nạp động vào một tiến trình không khởi tạo đúng (như Quickshell), engine sẽ gây lỗi `FATAL: Argument list is empty`.
3. **Mô hình Tương tác Hợp nhất (Unified Interaction Model)**: Làm sao để vừa có thể tương tác (click nút, nhập text, kéo 3D) trên hình nền, vừa không làm mất trải nghiệm sử dụng desktop thông thường (quét chuột, kéo cửa sổ).

---

## 2. Kiến trúc giải pháp Hợp nhất (Unified Interactive Architecture)

Hệ thống được thiết kế theo mô hình 3 tầng hợp nhất:

```
┌─────────────────────────────────────────────────────────────────┐
│ 1. TẦNG ĐIỀU KHIỂN & IPC (Control Layer)                        │
│    - Phím tắt Hyprland: SUPER + ALT + W                         │
│    - CLI Commands: toggle / reload / status                     │
│    - Giao tiếp qua UNIX Domain Socket (QLocalServer)            │
├─────────────────────────────────────────────────────────────────┤
│ 2. TẦNG CỬA SỔ WAYLAND (LayerShell Engine)                      │
│    - Layer: LayerBottom (nằm dưới app, nằm trên static bg)      │
│    - Input Masking động:                                        │
│        • Passthrough: view->setMask(QRegion()) [Rỗng]           │
│        • Full Interactive: view->setMask(QRegion(0,0,W,H))      │
│        • Selective: view->setMask(customBoundingBoxes)          │
│    - Keyboard Interactivity: OnDemand (chỉ nhận phím khi cần)   │
├─────────────────────────────────────────────────────────────────┤
│ 3. TẦNG NỘI DUNG WEB (DOM & CSS Events)                         │
│    - WebEngineView render HTML5/Canvas/CSS/JS                   │
│    - Lưu trữ LocalStorage, WebGL GPU acceleration               │
└─────────────────────────────────────────────────────────────────┘
```

---

## 3. Các cơ chế kỹ thuật cốt lõi

### 3.1. Phân tầng Layer Shell: Tại sao chọn `LayerBottom`?
Giao thức `wlr-layer-shell` định nghĩa 4 tầng:
- `LayerBackground` (0): Nơi các trình quản lý nền mặc định (như `omarchy-shell` hay `swaybg`) đang vẽ ảnh tĩnh của theme.
- `LayerBottom` (1): Tầng nằm **ngay trên** `LayerBackground` nhưng **nằm dưới** tất cả các cửa sổ thông thường (`toplevel`).

Bằng cách đưa `omarchy-html-wallpaper` vào `LayerBottom` trên monitor `HDMI-A-1`:
- Trang HTML sẽ phủ lên trên hình nền tĩnh của `omarchy-shell` trên `HDMI-A-1`.
- Các cửa sổ ứng dụng khác khi mở trên `HDMI-A-1` vẫn đè lên trang web bình thường.
- Không cần phải tắt hay can thiệp vào `omarchy-shell` trên các màn hình khác (như `eDP-1`).

### 3.2. Quản lý Input Mask động (Dynamic Input Masking)
Compositor Wayland xác định bề mặt nào nhận chuột dựa vào **Input Region**:
```cpp
void WallpaperManager::applyInteraction(const QString &screenName) {
    if (!cfg.interactive) {
        // Chế độ Passthrough: Vùng mask rỗng -> Chuột rơi xuyên qua desktop 100%
        view->setMask(QRegion());
        lsw->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
    } else {
        if (!cfg.regions.isEmpty()) {
            // Chế độ Vùng chỉ định: Chỉ các tọa độ định nghĩa mới bắt chuột
            QRegion selectiveMask;
            for (const QRect &r : cfg.regions) selectiveMask += r;
            view->setMask(selectiveMask);
        } else {
            // Chế độ Tương tác Toàn màn hình: Toàn bộ desktop nhận sự kiện cho web
            view->setMask(QRegion(0, 0, sz.width(), sz.height()));
        }
        // Cho phép gõ phím thông minh khi click vào input field
        lsw->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityOnDemand);
    }
}
```

### 3.3. Giao tiếp nội bộ không độ trễ (IPC Control)
Tiến trình daemon mở một socket UNIX tại `$XDG_RUNTIME_DIR/omarchy-html-wallpaper.sock`.
- Khi người dùng nhấn phím tắt hoặc gõ CLI `omarchy-html-wallpaper toggle`, một client socket ngắn hạn kết nối và gửi tín hiệu trong **dưới 1ms**.
- Trạng thái tương tác được lật ngay lập tức mà không cần khởi động lại tiến trình hay reload lại trang web.
- Trình quản lý tự động phát thông báo desktop qua `notify-send` để phản hồi trạng thái cho người dùng.

### 3.4. Quản lý vòng đời màn hình (Screen Hotplugging)
Sử dụng các tín hiệu `QGuiApplication::screenAdded` và `screenRemoved`:
- Cắm dây HDMI: Tự động phát hiện màn hình và khởi tạo WebEngineView tương ứng.
- Rút dây HDMI: Giải phóng tài nguyên và hủy view tương ứng.
