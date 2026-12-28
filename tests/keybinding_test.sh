#!/usr/bin/env bash
# Chạy install.sh/uninstall.sh trong HOME tạm, với công cụ build và systemctl giả.
set -euo pipefail

repo="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

mkdir -p "$tmp/repo" "$tmp/stubs" "$tmp/home/.config/hypr"
cp -r "$repo"/{install.sh,uninstall.sh,config,service,wallpapers} "$tmp/repo/"
mkdir "$tmp/repo/bin"
touch "$tmp/repo/bin/omarchy-html-wallpaper"
for cmd in qmake6 make g++ systemctl; do
    printf '#!/bin/sh\nexit 0\n' > "$tmp/stubs/$cmd"
    chmod +x "$tmp/stubs/$cmd"
done
export HOME="$tmp/home" PATH="$tmp/stubs:$PATH"
bindings="$HOME/.config/hypr/bindings.lua"
toggle='o.bind("SUPER + ALT + W", "Toggle HTML wallpaper", "omarchy-html-wallpaper toggle")'
edit='o.bind("SUPER + ALT + E", "Edit HTML wallpaper", "omarchy-html-wallpaper edit")'

run() { bash "$tmp/repo/$1" > "$tmp/log" 2>&1 || { cat "$tmp/log"; exit 1; }; }
fail() { echo "FAIL: $1" >&2; exit 1; }

printf -- '-- mine' > "$bindings"
run install.sh
run install.sh
for binding in "$toggle" "$edit"; do
    [[ "$(grep -cxF -- "$binding" "$bindings")" == 1 ]] || fail "phải thêm đúng một dòng: $binding"
done
run uninstall.sh
! grep -qF "omarchy-html-wallpaper" "$bindings" || fail "phải gỡ phím tắt"
grep -qxF -- '-- mine' "$bindings" || fail "phải giữ nội dung của người dùng"

for existing in "-- $toggle"$'\n'"-- $edit" \
    'o.bind("SUPER + ALT + W", "Other", "other")'$'\n''o.bind("SUPER + ALT + E", "Other", "other")'; do
    printf '%s\n' "$existing" > "$bindings"
    run install.sh
    run uninstall.sh
    [[ "$(<"$bindings")" == "$existing" ]] || fail "không được sửa: $existing"
done

rm "$bindings"
run install.sh
[[ ! -e "$bindings" ]] || fail "không được tạo bindings.lua"

echo "PASS"
