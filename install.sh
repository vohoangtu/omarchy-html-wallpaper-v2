#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BIN_NAME="omarchy-html-wallpaper"
INSTALL_BIN_DIR="$HOME/.local/bin"
CONFIG_DIR="$HOME/.config/omarchy"
WALLPAPERS_DIR="$CONFIG_DIR/wallpapers"
SYSTEMD_USER_DIR="$HOME/.config/systemd/user"

echo "=== Cài đặt Omarchy HTML Wallpaper Engine ==="

# 1. Kiểm tra các phụ thuộc cần thiết
echo "[1/5] Kiểm tra phụ thuộc hệ thống..."
for cmd in qmake6 make g++; do
    if ! command -v "$cmd" &>/dev/null; then
        echo "Lỗi: Không tìm thấy công cụ '$cmd'. Vui lòng cài đặt qua pacman (base-devel, qt6-base)." >&2
        exit 1
    fi
done

# 2. Biên dịch mã nguồn
echo "[2/5] Đang biên dịch mã nguồn..."
cd "$SCRIPT_DIR"
mkdir -p build bin
qmake6 wallpaper.pro -o build/Makefile
make -C build -j"$(nproc)"

# 3. Cài đặt binary
echo "[3/5] Cài đặt file thực thi vào $INSTALL_BIN_DIR..."
mkdir -p "$INSTALL_BIN_DIR"
if [[ -f "$SCRIPT_DIR/bin/$BIN_NAME" ]]; then
    install -m 755 "$SCRIPT_DIR/bin/$BIN_NAME" "$INSTALL_BIN_DIR/$BIN_NAME"
elif [[ -f "$SCRIPT_DIR/build/bin/$BIN_NAME" ]]; then
    install -m 755 "$SCRIPT_DIR/build/bin/$BIN_NAME" "$INSTALL_BIN_DIR/$BIN_NAME"
else
    echo "Lỗi: Không tìm thấy file thực thi sau khi biên dịch." >&2
    exit 1
fi

# 4. Thiết lập thư mục cấu hình và wallpaper mẫu
echo "[4/5] Khởi tạo cấu hình tại $CONFIG_DIR..."
mkdir -p "$WALLPAPERS_DIR"
if [[ ! -f "$CONFIG_DIR/html-backgrounds.json" ]]; then
    cp "$SCRIPT_DIR/config/html-backgrounds.json.example" "$CONFIG_DIR/html-backgrounds.json"
    echo "  -> Đã tạo $CONFIG_DIR/html-backgrounds.json"
fi

if [[ ! -f "$WALLPAPERS_DIR/hdmi.html" ]]; then
    cp "$SCRIPT_DIR/wallpapers/hdmi.html" "$WALLPAPERS_DIR/hdmi.html"
    echo "  -> Đã tạo wallpaper mẫu tại $WALLPAPERS_DIR/hdmi.html"
fi

# 5. Cài đặt và khởi chạy Systemd User Service
echo "[5/5] Cài đặt và kích hoạt Systemd user service..."
mkdir -p "$SYSTEMD_USER_DIR"
cp "$SCRIPT_DIR/service/$BIN_NAME.service" "$SYSTEMD_USER_DIR/$BIN_NAME.service"

systemctl --user daemon-reload
systemctl --user enable --now "$BIN_NAME.service"

echo ""
echo "=== Cài đặt hoàn tất thành công! ==="
echo "Trạng thái dịch vụ:"
systemctl --user status "$BIN_NAME.service" --no-pager || true
echo ""
echo "Bạn có thể chỉnh sửa trang HTML tại: $WALLPAPERS_DIR/hdmi.html"
echo "Và cấu hình màn hình tại: $CONFIG_DIR/html-backgrounds.json"
