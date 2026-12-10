#!/usr/bin/env bash
set -euo pipefail

# Chapri OS — VirtualBox VM & OVA Provisioner
# Configures VirtualBox with Debian_64, VMSVGA, USB Tablet Mouse, AT Keyboard, AHCI SATA, and Guest Additions.

VM_NAME="${VM_NAME:-ChapriOS-Debian64}"
ISO_PATH="${1:-$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)/build/chapri-os-1.0-amd64.iso}"
RAM_MB="${RAM_MB:-4096}"
CPUS="${CPUS:-4}"
DISK_MB="${DISK_MB:-32768}"
VM_DIR="${HOME}/VirtualBox VMs/${VM_NAME}"

if ! command -v VBoxManage >/dev/null 2>&1; then
  echo "Error: VBoxManage not found. Install VirtualBox first." >&2
  exit 1
fi

echo "[chapri-vbox] Creating VirtualBox VM '${VM_NAME}' (Debian_64)..."
VBoxManage createvm --name "${VM_NAME}" --ostype "Debian_64" --register

VBoxManage modifyvm "${VM_NAME}" \
  --memory "${RAM_MB}" \
  --cpus "${CPUS}" \
  --vram 128 \
  --graphicscontroller vmsvga \
  --accelerate3d on \
  --mouse usbtablet \
  --keyboard ps2 \
  --ioapic on \
  --rtcuseutc on \
  --boot1 dvd \
  --boot2 disk \
  --boot3 none \
  --nic1 nat \
  --audio-driver default \
  --audio-out on \
  --clipboard-mode bidirectional \
  --drag-and-drop bidirectional \
  --usb on \
  --usbxhci on

# Create SATA AHCI Storage + VDI Disk + DVD ISO Drive
VBoxManage createhd --filename "${VM_DIR}/${VM_NAME}.vdi" --size "${DISK_MB}" --format VDI
VBoxManage storagectl "${VM_NAME}" --name "SATA Controller" --add sata --controller IntelAhci --portcount 2 --bootable on
VBoxManage storageattach "${VM_NAME}" --storagectl "SATA Controller" --port 0 --device 0 --type hdd --medium "${VM_DIR}/${VM_NAME}.vdi"

if [ -f "${ISO_PATH}" ]; then
  VBoxManage storageattach "${VM_NAME}" --storagectl "SATA Controller" --port 1 --device 0 --type dvddrive --medium "${ISO_PATH}"
  echo "[chapri-vbox] Attached ISO: ${ISO_PATH}"
else
  echo "[chapri-vbox] Warning: ISO not found at ${ISO_PATH}; attach manually before booting."
fi

echo "[chapri-vbox] VM ready. Start with: VBoxManage startvm \"${VM_NAME}\""
echo "[chapri-vbox] Optional OVA export: VBoxManage export \"${VM_NAME}\" -o \"${VM_NAME}.ova\""
