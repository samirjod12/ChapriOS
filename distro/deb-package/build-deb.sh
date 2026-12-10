#!/usr/bin/env bash
set -euo pipefail

# Builds self-contained chapri-os-desktop_1.0.0_amd64.deb from compiled Chapri OS workspace

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
OUT_DIR="${1:-${ROOT_DIR}/distro/build}"
PKG_ROOT="${OUT_DIR}/chapri-os-desktop_1.0.0_amd64"

rm -rf "${PKG_ROOT}"
mkdir -p \
  "${PKG_ROOT}/DEBIAN" \
  "${PKG_ROOT}/opt/chapri-os" \
  "${PKG_ROOT}/usr/bin" \
  "${PKG_ROOT}/usr/share/xsessions" \
  "${PKG_ROOT}/usr/share/applications" \
  "${PKG_ROOT}/usr/share/icons/hicolor/256x256/apps" \
  "${PKG_ROOT}/etc/xdg/openbox" \
  "${PKG_ROOT}/etc/sudoers.d"

cat << 'EOF' > "${PKG_ROOT}/DEBIAN/control"
Package: chapri-os-desktop
Version: 1.0.0
Section: x11
Priority: optional
Architecture: amd64
Depends: nodejs (>= 20), chromium, openbox, lightdm, curl, xserver-xorg-core, xserver-xorg-input-libinput, xserver-xorg-input-evdev, virtualbox-guest-x11
Maintainer: Chapri OS Project <maintainers@chapri-os.org>
Description: Chapri OS Debian Desktop Shell and Session Manager
 Native Debian desktop environment for Chapri OS with integrated
 system telemetry, hardware driver integration, and VirtualBox support.
EOF

# Bundle server.ts into a standalone ESM server.mjs so Debian runtime requires zero node_modules
npx esbuild "${ROOT_DIR}/server.ts" \
  --bundle \
  --platform=node \
  --format=esm \
  --packages=external \
  --external:vite \
  --outfile="${PKG_ROOT}/opt/chapri-os/server.mjs" || true

# Fallback: copy runtime server.ts and production node_modules if esbuild externalizes express
mkdir -p "${PKG_ROOT}/opt/chapri-os/node_modules"
cp -r "${ROOT_DIR}/dist" "${PKG_ROOT}/opt/chapri-os/"
cp -r "${ROOT_DIR}/public" "${PKG_ROOT}/opt/chapri-os/"
cp "${ROOT_DIR}/server.ts" "${PKG_ROOT}/opt/chapri-os/"
cp "${ROOT_DIR}/package.json" "${PKG_ROOT}/opt/chapri-os/"

# Copy express runtime dependencies cleanly into /opt/chapri-os/node_modules
(
  cd "${ROOT_DIR}"
  npm ls --omit=dev --parseable 2>/dev/null | tail -n +2 | while read -r mod; do
    rel="${mod#${ROOT_DIR}/node_modules/}"
    if [ -n "${rel}" ] && [ -d "${mod}" ]; then
      mkdir -p "${PKG_ROOT}/opt/chapri-os/node_modules/$(dirname "${rel}")"
      cp -r "${mod}" "${PKG_ROOT}/opt/chapri-os/node_modules/${rel}" 2>/dev/null || true
    fi
  done
)

if [ -f "${ROOT_DIR}/public/assets/chapri-circle-logo.png" ]; then
  cp "${ROOT_DIR}/public/assets/chapri-circle-logo.png" \
    "${PKG_ROOT}/usr/share/icons/hicolor/256x256/apps/chapri-os.png"
fi

cat << 'EOF' > "${PKG_ROOT}/usr/bin/chapri-os-session"
#!/usr/bin/env bash
set -e

# Initialize VirtualBox guest integrations (mouse seamless, clipboard, display auto-resize)
if command -v VBoxClient-all >/dev/null 2>&1; then
  VBoxClient-all || true
fi

export NODE_ENV=production
export PORT=3000

cd /opt/chapri-os
if [ -f /opt/chapri-os/server.mjs ]; then
  node /opt/chapri-os/server.mjs >/tmp/chapri-os-server.log 2>&1 &
else
  node /opt/chapri-os/server.ts >/tmp/chapri-os-server.log 2>&1 &
fi
SERVER_PID=$!
trap "kill ${SERVER_PID} 2>/dev/null || true" EXIT

for _ in $(seq 1 25); do
  if curl -s http://127.0.0.1:3000/api/system/telemetry >/dev/null 2>&1; then
    break
  fi
  sleep 0.25
done

openbox --startup /etc/xdg/openbox/chapri-autostart &
exec chromium \
  --kiosk \
  --app=http://127.0.0.1:3000 \
  --no-first-run \
  --disable-infobars \
  --disable-session-crashed-bubble \
  --disable-features=TranslateUI
EOF
chmod +x "${PKG_ROOT}/usr/bin/chapri-os-session"

cat << 'EOF' > "${PKG_ROOT}/etc/xdg/openbox/chapri-autostart"
xsetroot -solid "#08090a"
xset -dpms
xset s off
EOF

cat << 'EOF' > "${PKG_ROOT}/usr/share/xsessions/chapri-os.desktop"
[Desktop Entry]
Name=Chapri OS
Comment=Chapri OS Debian Workstation Environment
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
echo "[chapri-deb] Built ${OUT_DIR}/chapri-os-desktop_1.0.0_amd64.deb"
