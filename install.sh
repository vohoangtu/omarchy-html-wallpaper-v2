#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BIN_NAME="omarchy-html-wallpaper"
INSTALL_BIN_DIR="$HOME/.local/bin"
CONFIG_DIR="$HOME/.config/omarchy"
WALLPAPERS_DIR="$CONFIG_DIR/wallpapers"
SYSTEMD_USER_DIR="$HOME/.config/systemd/user"
HYPR_BINDINGS="$HOME/.config/hypr/bindings.lua"

echo "=== Cài đặt Omarchy HTML Wallpaper Engine ==="

# 1. Kiểm tra các phụ thuộc cần thiết
echo "[1/6] Kiểm tra phụ thuộc hệ thống..."
for cmd in qmake6 make g++; do
    if ! command -v "$cmd" &>/dev/null; then
        echo "Lỗi: Không tìm thấy công cụ '$cmd'. Vui lòng cài đặt qua pacman (base-devel, qt6-base)." >&2
        exit 1
    fi
done

# 2. Biên dịch mã nguồn
echo "[2/6] Đang biên dịch mã nguồn..."
cd "$SCRIPT_DIR"
mkdir -p build bin
qmake6 wallpaper.pro -o build/Makefile
make -C build -j"$(nproc)"

# 3. Cài đặt binary
echo "[3/6] Cài đặt file thực thi vào $INSTALL_BIN_DIR..."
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
echo "[4/6] Khởi tạo cấu hình tại $CONFIG_DIR..."
mkdir -p "$WALLPAPERS_DIR"
if [[ ! -f "$CONFIG_DIR/html-backgrounds.json" ]]; then
    cp "$SCRIPT_DIR/config/html-backgrounds.json.example" "$CONFIG_DIR/html-backgrounds.json"
    echo "  -> Đã tạo $CONFIG_DIR/html-backgrounds.json"
fi

sample="$WALLPAPERS_DIR/hdmi.html"
sample_marker="$WALLPAPERS_DIR/.hdmi-bundled.sha256"
# Checksum of the bundled sample before the layout editor was added.
legacy_sample_hash="3217355cd7c1a3ce8736b316b282f7c7a2ec93f37fca55b563661d672c7f5af1"
installed_hash=""
if [[ -f "$sample" ]]; then
    read -r installed_hash _ < <(sha256sum "$sample")
fi
previous_hash=""
if [[ -f "$sample_marker" ]]; then
    read -r previous_hash < "$sample_marker"
fi
read -r bundled_hash _ < <(sha256sum "$SCRIPT_DIR/wallpapers/hdmi.html")
if [[ ! -e "$sample" && ! -L "$sample" ]] ||
    [[ -n "$installed_hash" && ! -L "$sample" &&
       ( "$installed_hash" == "$legacy_sample_hash" || "$installed_hash" == "$previous_hash" ||
         "$installed_hash" == "$bundled_hash" ) ]]; then
    mkdir -p "$WALLPAPERS_DIR/widgets/built-in"
    install -m 644 "$SCRIPT_DIR/wallpapers/effects.js" "$WALLPAPERS_DIR/effects.js"
    install -m 644 "$SCRIPT_DIR/wallpapers/widgets/built-in/"* "$WALLPAPERS_DIR/widgets/built-in/"
    if [[ ! -e "$WALLPAPERS_DIR/widgets/custom.js" && ! -L "$WALLPAPERS_DIR/widgets/custom.js" ]]; then
        install -m 644 "$SCRIPT_DIR/wallpapers/widgets/custom.js" "$WALLPAPERS_DIR/widgets/custom.js"
    fi
    if [[ "$installed_hash" != "$bundled_hash" ]]; then
        install -m 644 "$SCRIPT_DIR/wallpapers/hdmi.html" "$sample"
        echo "  -> Đã cập nhật wallpaper mẫu tại $sample"
    fi
    printf '%s\n' "$bundled_hash" > "$sample_marker"
fi

# 5. Thêm phím tắt Hyprland
add_binding() {
    local keys="$1" label="$2" command="$BIN_NAME $3"
    if grep -qF "$command" "$HYPR_BINDINGS"; then
        # Kể cả dòng đã bị comment: người dùng chủ động tắt thì không thêm lại.
        echo "  -> $keys: đã có sẵn, giữ nguyên"
    elif grep -qE "^[^-]*\"${keys//+/\\+}\"" "$HYPR_BINDINGS"; then
        echo "  -> $keys: bỏ qua vì đã được gán cho lệnh khác"
    else
        printf '\no.bind("%s", "%s", "%s")\n' "$keys" "$label" "$command" >> "$HYPR_BINDINGS"
        echo "  -> $keys: đã thêm"
    fi
}

echo "[5/6] Thiết lập phím tắt trong $HYPR_BINDINGS..."
if [[ -f "$HYPR_BINDINGS" ]]; then
    add_binding "SUPER + ALT + W" "Toggle HTML wallpaper" toggle
    add_binding "SUPER + ALT + E" "Edit HTML wallpaper" edit
else
    echo "  -> Bỏ qua: không tìm thấy file"
fi

# 6. Cài đặt và khởi chạy Systemd User Service
echo "[6/6] Cài đặt và kích hoạt Systemd user service..."
mkdir -p "$SYSTEMD_USER_DIR"
cp "$SCRIPT_DIR/service/$BIN_NAME.service" "$SYSTEMD_USER_DIR/$BIN_NAME.service"

systemctl --user daemon-reload
systemctl --user enable "$BIN_NAME.service"
systemctl --user restart "$BIN_NAME.service"

echo ""
echo "=== Cài đặt hoàn tất thành công! ==="
echo "Trạng thái dịch vụ:"
systemctl --user status "$BIN_NAME.service" --no-pager || true
echo ""
echo "Bạn có thể chỉnh sửa trang HTML tại: $WALLPAPERS_DIR/hdmi.html"
echo "Và cấu hình màn hình tại: $CONFIG_DIR/html-backgrounds.json"
