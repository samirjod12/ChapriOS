import { FsNode } from '../types/os';

export const INITIAL_FILESYSTEM: FsNode[] = [
  {
    name: '/',
    path: '/',
    type: 'dir',
    size: '4.0 KB',
    fileType: 'Directory',
    modifiedAt: '2026-12-10 08:00',
    permissions: 'drwxr-xr-x',
    owner: 'root',
  },
  {
    name: 'Workspace',
    path: '/Workspace',
    type: 'dir',
    size: '4.0 KB',
    fileType: 'Directory',
    modifiedAt: '2026-12-10 09:30',
    permissions: 'drwxr-xr-x',
    owner: 'chapri',
  },
  {
    name: 'chapri_distro_spec.md',
    path: '/Workspace/chapri_distro_spec.md',
    type: 'file',
    size: '14.2 KB',
    fileType: 'Markdown',
    modifiedAt: '2026-12-10 09:30',
    permissions: '-rw-r--r--',
    owner: 'chapri',
    content: `# Chapri OS 1.0 — Debian 13 (Trixie) Architecture

1. Base System: Debian GNU/Linux 13 (trixie) amd64 · Kernel 6.12.6-amd64
2. Input Subsystem: xserver-xorg-input-libinput + evdev + psmouse + atkbd + usbhid
3. Virtualization: VirtualBox Guest Additions (vboxguest, vboxsf, vboxvideo, VMSVGA)
4. CI/CD Build: GitHub Actions live-build workflow producing chapri-os-1.0-amd64.iso`,
  },
  {
    name: 'build-iso.sh',
    path: '/Workspace/build-iso.sh',
    type: 'file',
    size: '2.4 KB',
    fileType: 'Shell Script',
    modifiedAt: '2026-12-10 09:15',
    permissions: '-rwxr-xr-x',
    owner: 'chapri',
    content: `#!/usr/bin/env bash
# Chapri OS Debian Live-Build ISO Compiler
lb config --distribution trixie --architectures amd64 \\
  --archive-areas "main contrib non-free non-free-firmware" \\
  --iso-application "Chapri OS 1.0 (Debian)"
lb build`,
  },
  {
    name: 'chapri-os-vbox.sh',
    path: '/Workspace/chapri-os-vbox.sh',
    type: 'file',
    size: '1.8 KB',
    fileType: 'Shell Script',
    modifiedAt: '2026-12-10 09:00',
    permissions: '-rwxr-xr-x',
    owner: 'chapri',
    content: `VBoxManage createvm --name "ChapriOS-Debian64" --ostype "Debian_64" --register
VBoxManage modifyvm "ChapriOS-Debian64" --memory 4096 --cpus 4 \\
  --graphicscontroller vmsvga --mouse usbtablet --keyboard ps2 --clipboard-mode bidirectional`,
  },
  {
    name: 'Documents',
    path: '/Documents',
    type: 'dir',
    size: '4.0 KB',
    fileType: 'Directory',
    modifiedAt: '2026-12-06 16:20',
    permissions: 'drwxr-xr-x',
    owner: 'chapri',
  },
  {
    name: 'Debian_Release_Notes.txt',
    path: '/Documents/Debian_Release_Notes.txt',
    type: 'file',
    size: '6.4 KB',
    fileType: 'Document',
    modifiedAt: '2026-12-06 16:20',
    permissions: '-rw-r--r--',
    owner: 'chapri',
    content: `CHAPRI OS 1.0 (DEBIAN TRIXIE BASE)

- Preinstalled Debian input drivers: libinput, evdev, synaptics, psmouse, atkbd, usbhid.
- VirtualBox Guest Additions enabled out of the box (VBoxService + VBoxClient).
- Automated GitHub Actions ISO compilation via .github/workflows/build-chapri-iso.yml.`,
  },
  {
    name: 'Drivers',
    path: '/Drivers',
    type: 'dir',
    size: '4.0 KB',
    fileType: 'Directory',
    modifiedAt: '2026-12-10 08:00',
    permissions: 'drwxr-xr-x',
    owner: 'root',
  },
  {
    name: '40-libinput.conf',
    path: '/Drivers/40-libinput.conf',
    type: 'file',
    size: '1.1 KB',
    fileType: 'Xorg Config',
    modifiedAt: '2026-12-10 08:00',
    permissions: '-rw-r--r--',
    owner: 'root',
    content: `Section "InputClass"
    Identifier "chapri-libinput-pointer"
    MatchIsPointer "on"
    Driver "libinput"
    Option "AccelProfile" "adaptive"
EndSection

Section "InputClass"
    Identifier "chapri-libinput-keyboard"
    MatchIsKeyboard "on"
    Driver "libinput"
    Option "XkbLayout" "us"
EndSection`,
  },
  {
    name: 'chapri-drivers.conf',
    path: '/Drivers/chapri-drivers.conf',
    type: 'file',
    size: '620 B',
    fileType: 'Kernel Modules',
    modifiedAt: '2026-12-10 08:00',
    permissions: '-rw-r--r--',
    owner: 'root',
    content: `# Debian Hardware & VirtualBox Kernel Modules
psmouse
atkbd
usbhid
hid_generic
evdev
vboxguest
vboxsf
vboxvideo
nvme
ahci
xhci_hcd`,
  },
  {
    name: 'System',
    path: '/System',
    type: 'dir',
    size: '4.0 KB',
    fileType: 'Directory',
    modifiedAt: '2026-12-01 00:00',
    permissions: 'drwxr-xr-x',
    owner: 'root',
  },
  {
    name: 'os-release',
    path: '/System/os-release',
    type: 'file',
    size: '310 B',
    fileType: 'Config',
    modifiedAt: '2026-12-01 00:00',
    permissions: '-rw-r--r--',
    owner: 'root',
    content: `PRETTY_NAME="Chapri OS 1.0 (Debian Trixie)"
NAME="Chapri OS"
VERSION_ID="1.0"
VERSION="1.0 (Obsidian)"
ID=chapri
ID_LIKE=debian
DEBIAN_CODENAME=trixie`,
  },
  {
    name: 'sources.list',
    path: '/System/sources.list',
    type: 'file',
    size: '412 B',
    fileType: 'APT Sources',
    modifiedAt: '2026-12-01 00:00',
    permissions: '-rw-r--r--',
    owner: 'root',
    content: `deb http://deb.debian.org/debian trixie main contrib non-free non-free-firmware
deb http://security.debian.org/debian-security trixie-security main contrib non-free
deb https://repo.chapri-os.org/debian obsidian main`,
  },
];
