# Chapri OS — Debian 13 (Trixie) Build & VirtualBox Guide

## 1. GitHub Automated Compile (GitHub Actions)
Push this repository to GitHub. The workflow at `.github/workflows/build-chapri-iso.yml` automatically:
1. Builds the Chapri OS Desktop UI (`npm ci && npm run build`).
2. Installs Debian `live-build`, `debootstrap`, `xorriso`, and EFI/BIOS bootloaders.
3. Compiles `chapri-os-1.0-amd64.iso` with all Debian mouse, keyboard, GPU, storage, and VirtualBox Guest Additions drivers.
4. Publishes the `.iso` and checksums as a downloadable workflow artifact.

You can also trigger it manually from **Actions → Compile Chapri OS Debian ISO → Run workflow**.

## 2. Local Debian/Ubuntu Compile
```bash
sudo apt update && sudo apt install -y live-build debootstrap xorriso squashfs-tools
chmod +x distro/build-iso.sh
sudo ./distro/build-iso.sh
```

## 3. VirtualBox Setup
Run the included VirtualBox provisioner (configures `Debian_64`, `vmsvga` 3D graphics, `usbtablet` mouse, `ps2` keyboard, bidirectional clipboard/DnD, and `IntelAhci` SATA):
```bash
chmod +x distro/virtualbox/chapri-os-vbox.sh
./distro/virtualbox/chapri-os-vbox.sh distro/build/chapri-os-1.0-amd64.iso
VBoxManage startvm "ChapriOS-Debian64"
```
