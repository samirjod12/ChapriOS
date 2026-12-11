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
Depends: libqt6widgets6, libqt6gui6, libqt6svg6, qt6-qpa-plugins, libxcb-cursor0, libxkbcommon-x11-0, libgl1, libx11-6, openbox, lightdm, xterm, x11-xserver-utils, xinput, pciutils, alsa-utils, fonts-inter, fonts-jetbrains-mono, xserver-xorg-core, xserver-xorg-input-libinput, xserver-xorg-input-evdev, xserver-xorg-video-vmware, xdg-utils, parted, dosfstools, e2fsprogs, rsync
Recommends: chromium, calamares, network-manager, bluez, rfkill, grub-efi-amd64-bin, grub-pc-bin, squashfs-tools, virtualbox-guest-x11 | spice-vdagent
Maintainer: Chapri OS Project <maintainers@chapri-os.org>
Description: Chapri OS Native C++ Qt6 Debian Desktop Environment
 Native C++20 Qt6 desktop environment (chapri-shell) with real POSIX bash PTY terminal,
 native filesystem manager, live /proc monitor, APT package center, portable USB OS installer, and hardware tools.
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

cat << 'EOF' > "${PKG_ROOT}/usr/share/applications/chapri-installer.desktop"
[Desktop Entry]
Name=Install Chapri OS
Comment=Install Chapri OS to Disk or Portable USB Pendrive
Exec=/usr/bin/chapri-shell
Icon=chapri-os
Type=Application
Categories=System;
EOF

cat << 'USBEFO' > "${PKG_ROOT}/usr/bin/chapri-usb-install"
#!/usr/bin/env bash
set -euo pipefail

if [ "$(id -u)" -ne 0 ]; then
  echo "Error: chapri-usb-install must be run as root (via sudo)." >&2
  exit 1
fi

DEVICE=""
TARGET_HOST="chapri-portable"
TARGET_USER="chapri"
TARGET_PASS="chapri"
DELETE_ISO=""

while [ $# -gt 0 ]; do
  case "$1" in
    --device)     DEVICE="${2:-}"; shift 2 ;;
    --hostname)   TARGET_HOST="${2:-chapri-portable}"; shift 2 ;;
    --user)       TARGET_USER="${2:-chapri}"; shift 2 ;;
    --password)   TARGET_PASS="${2:-chapri}"; shift 2 ;;
    --delete-iso) DELETE_ISO="${2:-}"; shift 2 ;;
    *) echo "Unknown option: $1" >&2; exit 1 ;;
  esac
done

if [ -z "$DEVICE" ] || [ ! -b "$DEVICE" ]; then
  echo "Error: Target block device '$DEVICE' not found." >&2
  exit 1
fi

case "$DEVICE" in
  /dev/sd[a-z]*|/dev/nvme[0-9]*n[0-9]*|/dev/vd[a-z]*|/dev/mmcblk[0-9]*) ;;
  *)
    echo "Error: Refusing unsupported device path '$DEVICE'." >&2
    exit 1
    ;;
esac

ROOT_SRC="$(findmnt -n -o SOURCE / 2>/dev/null || true)"
ROOT_PK="$(lsblk -no PKNAME "$ROOT_SRC" 2>/dev/null || true)"
if [ -n "$ROOT_PK" ] && [ "/dev/$ROOT_PK" = "$DEVICE" ]; then
  echo "Error: Refusing to overwrite the active system disk ($DEVICE)." >&2
  exit 1
fi

MNT="/mnt/chapri-portable-$$"
cleanup() {
  set +e
  for mp in "$MNT/sys/firmware/efi/efivars" "$MNT/dev/pts" "$MNT/dev" "$MNT/proc" "$MNT/sys" "$MNT/boot/efi" "$MNT"; do
    if mountpoint -q "$mp" 2>/dev/null; then
      umount -lf "$mp" 2>/dev/null || true
    fi
  done
  rmdir "$MNT" 2>/dev/null || true
}
trap cleanup EXIT

echo "[ 5%] Unmounting existing partitions on $DEVICE..."
for p in $(lsblk -ln -o PATH "$DEVICE" | tail -n +2); do
  swapoff "$p" 2>/dev/null || true
  umount -lf "$p" 2>/dev/null || true
done

echo "[12%] Partitioning $DEVICE (GPT: BIOS Boot + FAT32 EFI + ext4 Root)..."
parted -s "$DEVICE" mklabel gpt
parted -s "$DEVICE" mkpart biosboot 1MiB 3MiB
parted -s "$DEVICE" set 1 bios_grub on
parted -s "$DEVICE" mkpart ESP fat32 3MiB 259MiB
parted -s "$DEVICE" set 2 esp on
parted -s "$DEVICE" mkpart rootfs ext4 259MiB 100%
partprobe "$DEVICE" || true
udevadm settle || sleep 2

if [[ "$DEVICE" == *nvme* ]] || [[ "$DEVICE" == *mmcblk* ]]; then
  EFI_PART="${DEVICE}p2"
  ROOT_PART="${DEVICE}p3"
else
  EFI_PART="${DEVICE}2"
  ROOT_PART="${DEVICE}3"
fi

if [ ! -b "$EFI_PART" ] || [ ! -b "$ROOT_PART" ]; then
  echo "Error: Expected partitions $EFI_PART and $ROOT_PART did not appear." >&2
  exit 1
fi

echo "[22%] Formatting EFI System Partition ($EFI_PART) & Portable ext4 Root ($ROOT_PART)..."
mkfs.vfat -F32 -n CHAPRI_EFI "$EFI_PART"
mkfs.ext4 -F -L CHAPRI_OS "$ROOT_PART"

mkdir -p "$MNT"
mount "$ROOT_PART" "$MNT"
mkdir -p "$MNT/boot/efi"
mount "$EFI_PART" "$MNT/boot/efi"

echo "[32%] Installing Chapri OS root filesystem onto $DEVICE..."
SQUASH=""
for cand in /run/live/medium/live/filesystem.squashfs /lib/live/mount/medium/live/filesystem.squashfs; do
  if [ -f "$cand" ]; then
    SQUASH="$cand"
    break
  fi
done

if [ -n "$SQUASH" ] && command -v unsquashfs >/dev/null 2>&1; then
  echo "[35%] Extracting Live SquashFS ($SQUASH)..."
  unsquashfs -f -d "$MNT" "$SQUASH"
else
  echo "[35%] Cloning installed Chapri OS system tree..."
  rsync -aHAX --numeric-ids \
    --exclude='/dev/*' --exclude='/proc/*' --exclude='/sys/*' \
    --exclude='/tmp/*' --exclude='/run/*' --exclude='/mnt/*' \
    --exclude='/media/*' --exclude='/lost+found' --exclude='*.iso' \
    / "$MNT/"
fi

echo "[72%] Configuring mounts, hostname, user account & portable system services..."
mkdir -p "$MNT/dev" "$MNT/dev/pts" "$MNT/proc" "$MNT/sys" "$MNT/run" "$MNT/tmp" "$MNT/mnt" "$MNT/media"
chmod 1777 "$MNT/tmp"

ROOT_UUID="$(blkid -s UUID -o value "$ROOT_PART")"
EFI_UUID="$(blkid -s UUID -o value "$EFI_PART")"
cat << FSTAB > "$MNT/etc/fstab"
UUID=${ROOT_UUID}  /          ext4  errors=remount-ro,noatime  0  1
UUID=${EFI_UUID}   /boot/efi  vfat  umask=0077                 0  2
FSTAB

echo "$TARGET_HOST" > "$MNT/etc/hostname"
cat << HOSTS > "$MNT/etc/hosts"
127.0.0.1   localhost
127.0.1.1   ${TARGET_HOST}
HOSTS

chroot "$MNT" env TARGET_USER="$TARGET_USER" TARGET_PASS="$TARGET_PASS" /bin/bash -s << 'CHROOTEOF'
  set -e
  if ! id "$TARGET_USER" >/dev/null 2>&1; then
    useradd -m -s /bin/bash -G sudo,video,audio,plugdev,netdev,bluetooth "$TARGET_USER"
  fi
  printf '%s:%s\n' "$TARGET_USER" "$TARGET_PASS" | chpasswd
  printf '%s ALL=(ALL) NOPASSWD: ALL\n' "$TARGET_USER" > /etc/sudoers.d/chapri-portable
  chmod 0440 /etc/sudoers.d/chapri-portable
  systemctl enable NetworkManager 2>/dev/null || true
  systemctl enable bluetooth 2>/dev/null || true
  systemctl enable lightdm 2>/dev/null || true
CHROOTEOF

echo "[85%] Installing dual-mode UEFI + Legacy BIOS GRUB bootloader onto $DEVICE..."
mount --bind /dev "$MNT/dev"
mount --bind /dev/pts "$MNT/dev/pts"
mount -t proc proc "$MNT/proc"
mount -t sysfs sysfs "$MNT/sys"
if [ -d /sys/firmware/efi/efivars ]; then
  mount --bind /sys/firmware/efi/efivars "$MNT/sys/firmware/efi/efivars" || true
fi

chroot "$MNT" grub-install --target=x86_64-efi --efi-directory=/boot/efi --bootloader-id=ChapriOS --removable --no-nvram "$DEVICE" || true
chroot "$MNT" grub-install --target=i386-pc --recheck "$DEVICE" || true
chroot "$MNT" update-grub || true

echo "[95%] Verifying portable OS installation & flushing disk buffers..."
sync
if [ ! -f "$MNT/usr/bin/chapri-shell" ] || [ ! -d "$MNT/boot/grub" ]; then
  echo "Error: Verification failed on $MNT (missing bootloader or desktop shell)." >&2
  exit 1
fi

if [ -n "$DELETE_ISO" ] && [ -f "$DELETE_ISO" ]; then
  case "$DELETE_ISO" in
    *.iso|*.ISO)
      rm -f "$DELETE_ISO"
      echo "[98%] Deleted source ISO image ($DELETE_ISO) as requested."
      ;;
  esac
fi

echo "[100%] Portable Chapri OS installation complete on $DEVICE! Safely eject or reboot from USB."
USBEFO
chmod 755 "${PKG_ROOT}/usr/bin/chapri-usb-install"

cat << 'EOF' > "${PKG_ROOT}/etc/sudoers.d/chapri"
chapri ALL=(ALL) NOPASSWD: ALL
EOF
chmod 0440 "${PKG_ROOT}/etc/sudoers.d/chapri"

mkdir -p "${OUT_DIR}"
dpkg-deb --build "${PKG_ROOT}" "${OUT_DIR}/chapri-os-desktop_1.0.0_amd64.deb"
echo "[chapri-deb] Built native C++ package ${OUT_DIR}/chapri-os-desktop_1.0.0_amd64.deb"
