#!/usr/bin/env bash
set -euo pipefail

BIN_NAME="omarchy-html-wallpaper"
INSTALL_BIN_DIR="$HOME/.local/bin"
SYSTEMD_USER_DIR="$HOME/.config/systemd/user"
HYPR_BINDINGS="$HOME/.config/hypr/bindings.lua"

echo "=== Gỡ cài đặt Omarchy HTML Wallpaper Engine ==="

# 1. Dừng và vô hiệu hóa service
if systemctl --user is-active --quiet "$BIN_NAME.service" 2>/dev/null; then
    echo "Dừng dịch vụ $BIN_NAME..."
    systemctl --user stop "$BIN_NAME.service"
fi

if systemctl --user is-enabled --quiet "$BIN_NAME.service" 2>/dev/null; then
    echo "Vô hiệu hóa dịch vụ $BIN_NAME..."
    systemctl --user disable "$BIN_NAME.service"
fi

# 2. Xóa service file
if [[ -f "$SYSTEMD_USER_DIR/$BIN_NAME.service" ]]; then
    rm -f "$SYSTEMD_USER_DIR/$BIN_NAME.service"
    systemctl --user daemon-reload
    echo "Đã xóa service file."
fi

# 3. Xóa binary thực thi
if [[ -f "$INSTALL_BIN_DIR/$BIN_NAME" ]]; then
    rm -f "$INSTALL_BIN_DIR/$BIN_NAME"
    echo "Đã xóa file thực thi $INSTALL_BIN_DIR/$BIN_NAME."
fi

# 4. Xóa phím tắt do install.sh thêm vào
if [[ -f "$HYPR_BINDINGS" ]]; then
    sed -i --follow-symlinks \
        -e "/^o\.bind(\"SUPER + ALT + W\", \"Toggle HTML wallpaper\", \"$BIN_NAME toggle\")\$/d" \
        -e "/^o\.bind(\"SUPER + ALT + E\", \"Edit HTML wallpaper\", \"$BIN_NAME edit\")\$/d" \
        "$HYPR_BINDINGS"
    echo "Đã gỡ phím tắt khỏi $HYPR_BINDINGS."
fi

echo ""
echo "Lưu ý: Các file cấu hình và hình nền HTML của bạn trong ~/.config/omarchy/ vẫn được giữ nguyên."
echo "=== Gỡ cài đặt hoàn tất! ==="
