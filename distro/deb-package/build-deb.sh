#!/usr/bin/env bash
set -euo pipefail

# Compiles native C++20 Qt6 chapri-shell and packages chapri-os-desktop_1.0.0_amd64.deb

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
OUT_DIR="${1:-${ROOT_DIR}/distro/build}"
PKG_ROOT="${OUT_DIR}/chapri-os-desktop_1.0.0_amd64"
NATIVE_SRC="${ROOT_DIR}/distro/native-os"
NATIVE_BUILD="${OUT_DIR}/native-build"

rm -rf "${PKG_ROOT}" "${NATIVE_BUILD}"
mkdir -p \
  "${PKG_ROOT}/DEBIAN" \
  "${PKG_ROOT}/usr/bin" \
  "${PKG_ROOT}/usr/share/xsessions" \
  "${PKG_ROOT}/usr/share/applications" \
  "${PKG_ROOT}/usr/share/pixmaps" \
  "${PKG_ROOT}/usr/share/icons/hicolor/256x256/apps" \
  "${PKG_ROOT}/usr/share/themes/ChapriObsidian/openbox-3" \
  "${PKG_ROOT}/etc/xdg/openbox" \
  "${PKG_ROOT}/etc/sudoers.d"

echo "[chapri-deb] Compiling native C++20 Qt6 Chapri OS desktop shell..."
cmake -S "${NATIVE_SRC}" -B "${NATIVE_BUILD}" -DCMAKE_BUILD_TYPE=Release
cmake --build "${NATIVE_BUILD}" -j"$(nproc)"
cp "${NATIVE_BUILD}/chapri-shell" "${PKG_ROOT}/usr/bin/chapri-shell"
chmod 755 "${PKG_ROOT}/usr/bin/chapri-shell"

cat << 'EOF' > "${PKG_ROOT}/DEBIAN/control"
Package: chapri-os-desktop
Version: 1.0.0
Section: x11
Priority: optional
Architecture: amd64
Depends: libqt6widgets6, libqt6gui6, libqt6svg6, qt6-qpa-plugins, libxcb-cursor0, libxkbcommon-x11-0, libgl1, libx11-6, openbox, lightdm, xterm, x11-xserver-utils, xinput, pciutils, alsa-utils, fonts-inter, fonts-jetbrains-mono, xserver-xorg-core, xserver-xorg-input-libinput, xserver-xorg-input-evdev, xserver-xorg-video-vmware, xdg-utils
Recommends: chromium, calamares, virtualbox-guest-x11 | spice-vdagent
Maintainer: Chapri OS Project <maintainers@chapri-os.org>
Description: Chapri OS Native C++ Qt6 Debian Desktop Environment
 Native C++20 Qt6 desktop environment (chapri-shell) with real POSIX bash PTY terminal,
 native filesystem manager, live /proc monitor, APT package center, and hardware driver tools.
EOF

if [ -f "${ROOT_DIR}/public/assets/chapri-circle-logo.png" ]; then
  cp "${ROOT_DIR}/public/assets/chapri-circle-logo.png" \
    "${PKG_ROOT}/usr/share/icons/hicolor/256x256/apps/chapri-os.png"
  cp "${ROOT_DIR}/public/assets/chapri-circle-logo.png" \
    "${PKG_ROOT}/usr/share/pixmaps/chapri-circle-logo.png"
fi

if [ -f "${ROOT_DIR}/public/assets/aistudio/image_409be93f.png" ]; then
  cp "${ROOT_DIR}/public/assets/aistudio/image_409be93f.png" \
    "${PKG_ROOT}/usr/share/pixmaps/chapri-logo-full.png"
fi

# Openbox dark monochrome window border & titlebar theme matching Chapri OS
cat << 'EOF' > "${PKG_ROOT}/usr/share/themes/ChapriObsidian/openbox-3/themerc"
border.width: 1
padding.width: 8
padding.height: 5
window.handle.width: 0
window.client.padding.width: 0
window.client.padding.height: 0
menu.border.width: 1
window.active.title.bg: flat solid
window.active.title.bg.color: #0e1012
window.inactive.title.bg: flat solid
window.inactive.title.bg.color: #0a0b0d
window.active.label.bg: parentrelative
window.active.label.text.color: #e4e7eb
window.inactive.label.bg: parentrelative
window.inactive.label.text.color: #71717a
window.active.border.color: #262b31
window.inactive.border.color: #1d2126
window.active.button.unpressed.bg: parentrelative
window.active.button.unpressed.image.color: #a1a1aa
window.active.button.hover.bg: flat solid
window.active.button.hover.bg.color: #1d2126
window.active.button.hover.image.color: #ffffff
window.active.button.close.hover.bg: flat solid
window.active.button.close.hover.bg.color: #3f3f46
window.inactive.button.unpressed.bg: parentrelative
window.inactive.button.unpressed.image.color: #52525b
EOF

# Openbox configuration reserving top status bar (34px) and bottom dock (68px)
cat << 'EOF' > "${PKG_ROOT}/etc/xdg/openbox/chapri-rc.xml"
<?xml version="1.0" encoding="UTF-8"?>
<openbox_config xmlns="http://openbox.org/3.4/rc">
  <resistance>
    <strength>10</strength>
    <screen_edge_strength>20</screen_edge_strength>
  </resistance>
  <focus>
    <focusNew>yes</focusNew>
    <followMouse>no</followMouse>
    <raiseOnFocus>no</raiseOnFocus>
  </focus>
  <placement>
    <policy>Smart</policy>
    <center>yes</center>
  </placement>
  <theme>
    <name>ChapriObsidian</name>
    <titleLayout>LIMC</titleLayout>
    <keepBorder>yes</keepBorder>
    <animateIconify>no</animateIconify>
  </theme>
  <desktops>
    <number>1</number>
    <firstdesk>1</firstdesk>
  </desktops>
  <margins>
    <top>28</top>
    <bottom>76</bottom>
    <left>0</left>
    <right>0</right>
  </margins>
</openbox_config>
EOF

cat << 'EOF' > "${PKG_ROOT}/usr/bin/chapri-os-session"
#!/usr/bin/env bash
set -e

if command -v VBoxClient-all >/dev/null 2>&1; then
  VBoxClient-all || true
fi

mkdir -p \
  "${HOME}/Desktop" \
  "${HOME}/Desktop/Shader Sketches" \
  "${HOME}/Documents" \
  "${HOME}/Downloads" \
  "${HOME}/Pictures" \
  "${HOME}/Music" \
  "${HOME}/Projects" \
  "${HOME}/.local/share/Trash/files" \
  "${HOME}/.local/share/Trash/info" \
  "${HOME}/.config/chapri-os"

if [ ! -f "${HOME}/Desktop/Shader Sketches/snell-refraction.glsl" ]; then
  cat << 'GLSLEOF' > "${HOME}/Desktop/Shader Sketches/snell-refraction.glsl"
// Signed Distance Field + Snell Meniscus Refraction
float sdRoundedBox(vec2 p, vec2 b, float r) {
  vec2 q = abs(p) - (b - r);
  return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}

vec2 computeRefraction(vec2 grad, float distIn, float bezel, float ior) {
  float t = clamp(distIn / max(bezel, 1.0), 0.0, 1.0);
  float meniscus = pow(1.0 - t, 1.85);
  return -grad * meniscus * ior * bezel;
}
GLSLEOF
fi

if [ ! -f "${HOME}/Desktop/Welcome to Chapri OS.md" ]; then
  cat << 'MDEOF' > "${HOME}/Desktop/Welcome to Chapri OS.md"
# Chapri OS — Native C++20 Liquid Glass Linux Desktop

Built natively in C++20 & Qt6 on Debian Linux (`chapri-shell`).

## Desktop Features
- **Free Icon Drag & Drop**: Drag icons anywhere on the desktop or onto the Dock Trash.
- **Blue Box Marquee Selection**: Click and drag on empty desktop space to select multiple icons.
- **Rich Right-Click Context Menus**: Create folders/documents, open Terminal here, sort/align, inspect metadata, or customize Liquid Glass.
- **Liquid Glass Studio**: Drag the live Regular Glass pill and tune Refraction, Bezel Width, Chromatic Dispersion, and Blur in real time.
MDEOF
fi

xsetroot -solid "#08090a" || true
xset -dpms || true
xset s off || true
xrandr --auto || true

openbox --config-file /etc/xdg/openbox/chapri-rc.xml &
sleep 0.4

exec /usr/bin/chapri-shell
EOF
chmod +x "${PKG_ROOT}/usr/bin/chapri-os-session"

cat << 'EOF' > "${PKG_ROOT}/usr/share/xsessions/chapri-os.desktop"
[Desktop Entry]
Name=Chapri OS
Comment=Chapri OS Native C++ Debian Desktop Environment
Exec=/usr/bin/chapri-os-session
Icon=chapri-os
Type=Application
DesktopNames=ChapriOS
EOF

cat << 'EOF' > "${PKG_ROOT}/etc/sudoers.d/chapri"
chapri ALL=(ALL) NOPASSWD: ALL
EOF
chmod 0440 "${PKG_ROOT}/etc/sudoers.d/chapri"

mkdir -p "${OUT_DIR}"
dpkg-deb --build "${PKG_ROOT}" "${OUT_DIR}/chapri-os-desktop_1.0.0_amd64.deb"
echo "[chapri-deb] Built native C++ package ${OUT_DIR}/chapri-os-desktop_1.0.0_amd64.deb"
