#!/usr/bin/env bash
set -euo pipefail

# Chapri OS — Original Debian Live-Build ISO Compiler
# Compiles chapri-os-desktop_1.0.0_amd64.deb + bootable chapri-os-1.0-amd64.iso

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
DISTRO_DIR="${ROOT_DIR}/distro"
BUILD_DIR="${DISTRO_DIR}/build"
DEBIAN_CODENAME="${DEBIAN_CODENAME:-trixie}"
TARGET_ARCH="${TARGET_ARCH:-amd64}"

echo "[chapri-os] 1/4 Building Chapri OS UI bundle..."
if [ ! -d "${ROOT_DIR}/dist" ]; then
  (cd "${ROOT_DIR}" && { [ -f package-lock.json ] && npm ci --legacy-peer-deps || npm install --legacy-peer-deps; } && npm run build)
fi

rm -rf "${BUILD_DIR}"
mkdir -p "${BUILD_DIR}"

echo "[chapri-os] 2/4 Preparing native Debian .deb package..."
if [ -f "${DISTRO_DIR}/prebuild/chapri-os-desktop_1.0.0_amd64.deb" ]; then
  cp "${DISTRO_DIR}/prebuild/chapri-os-desktop_1.0.0_amd64.deb" "${BUILD_DIR}/"
else
  chmod +x "${DISTRO_DIR}/deb-package/build-deb.sh"
  "${DISTRO_DIR}/deb-package/build-deb.sh" "${BUILD_DIR}"
fi

cd "${BUILD_DIR}"

if [ ! -e "/usr/share/debootstrap/scripts/${DEBIAN_CODENAME}" ] && [ -e "/usr/share/debootstrap/scripts/sid" ]; then
  ln -sf /usr/share/debootstrap/scripts/sid "/usr/share/debootstrap/scripts/${DEBIAN_CODENAME}"
fi

EXTRA_LB_FLAGS=()
if lb config --help 2>&1 | grep -q -- '--bootloaders'; then
  EXTRA_LB_FLAGS+=(--bootloaders "syslinux,grub-efi")
fi

echo "[chapri-os] 3/4 Configuring Debian ${DEBIAN_CODENAME} (${TARGET_ARCH}) live-build..."
lb config \
  --mode debian \
  --distribution "${DEBIAN_CODENAME}" \
  --architectures "${TARGET_ARCH}" \
  --binary-images iso-hybrid \
  --archive-areas "main contrib non-free non-free-firmware" \
  --mirror-bootstrap "http://deb.debian.org/debian" \
  --mirror-chroot "http://deb.debian.org/debian" \
  --mirror-binary "http://deb.debian.org/debian" \
  --security false \
  --keyring-packages debian-archive-keyring \
  --bootappend-live "boot=live components quiet splash plymouth.theme=chapri-os hostname=chapri-os username=chapri locales=en_US.UTF-8" \
  --iso-application "Chapri OS 1.0 (Debian)" \
  --iso-publisher "Chapri OS Project" \
  --iso-volume "CHAPRI_OS_1_0" \
  --debian-installer false \
  --memtest none \
  "${EXTRA_LB_FLAGS[@]}"

mkdir -p \
  config/package-lists \
  config/packages.chroot \
  config/includes.chroot/etc/X11/xorg.conf.d \
  config/includes.chroot/etc/modules-load.d \
  config/includes.chroot/etc/udev/rules.d \
  config/includes.chroot/etc/lightdm/lightdm.conf.d \
  config/includes.chroot/etc/calamares/branding/chapri-os \
  config/includes.chroot/usr/share/plymouth/themes/chapri-os \
  config/bootloaders \
  config/hooks/live

# Preserve default live-build bootloader configs (grub/isolinux) before overriding splash
if [ -d /usr/share/live/build/bootloaders ]; then
  cp -r /usr/share/live/build/bootloaders/* config/bootloaders/
fi

# Install chapri-os-desktop .deb directly into live rootfs
cp "${BUILD_DIR}/chapri-os-desktop_1.0.0_amd64.deb" config/packages.chroot/

# Copy Debian driver manifests, X11, udev, Calamares & Plymouth configs
cp "${DISTRO_DIR}/config/package-lists/"*.list.chroot config/package-lists/
cp "${DISTRO_DIR}/config/includes.chroot/etc/X11/xorg.conf.d/"* config/includes.chroot/etc/X11/xorg.conf.d/
cp "${DISTRO_DIR}/config/includes.chroot/etc/modules-load.d/"* config/includes.chroot/etc/modules-load.d/
cp "${DISTRO_DIR}/config/includes.chroot/etc/udev/rules.d/"* config/includes.chroot/etc/udev/rules.d/
cp -r "${DISTRO_DIR}/config/includes.chroot/etc/calamares/"* config/includes.chroot/etc/calamares/
cp "${DISTRO_DIR}/config/includes.chroot/usr/share/plymouth/themes/chapri-os/"* config/includes.chroot/usr/share/plymouth/themes/chapri-os/

# Embed user's Chapri OS logos for Plymouth, Calamares, and GRUB2/Syslinux bootloaders
if [ -f "${ROOT_DIR}/public/assets/chapri-circle-logo.png" ]; then
  cp "${ROOT_DIR}/public/assets/chapri-circle-logo.png" config/includes.chroot/usr/share/plymouth/themes/chapri-os/
  cp "${ROOT_DIR}/public/assets/chapri-circle-logo.png" config/includes.chroot/etc/calamares/branding/chapri-os/
fi
if [ -f "${ROOT_DIR}/public/assets/aistudio/image_409be93f.png" ]; then
  cp "${ROOT_DIR}/public/assets/aistudio/image_409be93f.png" config/includes.chroot/etc/calamares/branding/chapri-os/chapri-splash.png
  for bdir in grub-pc isolinux syslinux_common; do
    if [ -d "config/bootloaders/${bdir}" ]; then
      rm -f "config/bootloaders/${bdir}/splash.svg"
      cp "${ROOT_DIR}/public/assets/aistudio/image_409be93f.png" "config/bootloaders/${bdir}/splash.png"
    fi
  done
fi

# Configure LightDM autologin into Chapri OS session + os-release identity
cat << 'EOF' > config/includes.chroot/etc/lightdm/lightdm.conf.d/50-chapri-os.conf
[Seat:*]
autologin-user=chapri
autologin-user-timeout=0
user-session=chapri-os
EOF

cat << 'EOF' > config/includes.chroot/etc/os-release
PRETTY_NAME="Chapri OS 1.0 (Debian Trixie)"
NAME="Chapri OS"
VERSION_ID="1.0"
VERSION="1.0 (Obsidian)"
VERSION_CODENAME=obsidian
ID=chapri
ID_LIKE=debian
DEBIAN_CODENAME=trixie
EOF

cat << 'EOF' > config/hooks/live/0100-chapri-branding.hook.chroot
#!/bin/sh
set -e
plymouth-set-default-theme -R chapri-os || true
systemctl enable NetworkManager || true
systemctl enable lightdm || true
EOF
chmod +x config/hooks/live/0100-chapri-branding.hook.chroot

echo "[chapri-os] 4/4 Compiling Debian ISO image..."
lb build

ISO_FILE=$(ls -1 *.iso | head -n 1 || true)
if [ -n "${ISO_FILE}" ]; then
  mv "${ISO_FILE}" "chapri-os-1.0-${TARGET_ARCH}.iso"
  echo "[chapri-os] Success: ${BUILD_DIR}/chapri-os-1.0-${TARGET_ARCH}.iso"
else
  echo "[chapri-os] Error: ISO was not generated." >&2
  exit 1
fi
