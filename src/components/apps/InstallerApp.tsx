import { useState } from 'react';
import { Check, Download, HardDrive } from 'lucide-react';

const STEPS = ['Welcome', 'Keyboard & Locale', 'Disk Partition', 'Account', 'Install'];

export function InstallerApp() {
  const [step, setStep] = useState(0);
  const [keyboard, setKeyboard] = useState('us (English US)');
  const [targetDisk, setTargetDisk] = useState('/dev/sda — VirtualBox VBOX HARDDISK (32.0 GiB)');
  const [fsType, setFsType] = useState<'ext4' | 'btrfs'>('ext4');
  const [username, setUsername] = useState('chapri');
  const [hostname, setHostname] = useState('chapri-os');
  const [progress, setProgress] = useState(0);
  const [installing, setInstalling] = useState(false);
  const [completed, setCompleted] = useState(false);

  const startInstall = () => {
    setInstalling(true);
    setProgress(0);
    const id = setInterval(() => {
      setProgress((prev) => {
        if (prev >= 100) {
          clearInterval(id);
          setInstalling(false);
          setCompleted(true);
          return 100;
        }
        return prev + 10;
      });
    }, 260);
  };

  return (
    <div className="flex h-full bg-[#0e1012] text-zinc-200 text-xs">
      {/* Left Calamares Sidebar */}
      <aside className="w-44 shrink-0 border-r border-[#262b31] bg-[#0a0b0d] p-4 flex flex-col justify-between">
        <div className="space-y-4">
          <div className="flex items-center gap-2.5">
            <img
              src="/assets/chapri-circle-logo.png"
              alt="Chapri OS"
              referrerPolicy="no-referrer"
              className="w-6 h-6 object-contain"
            />
            <div>
              <div className="font-semibold text-zinc-100 leading-none">Chapri OS</div>
              <div className="text-[10px] font-mono text-zinc-500 mt-0.5">Calamares 3.3</div>
            </div>
          </div>

          <div className="space-y-1">
            {STEPS.map((label, idx) => (
              <div
                key={label}
                className={`px-2.5 py-1.5 rounded text-[11px] flex items-center justify-between ${
                  idx === step
                    ? 'bg-[#1d2126] text-white font-medium'
                    : idx < step
                    ? 'text-zinc-300'
                    : 'text-zinc-500'
                }`}
              >
                <span>{label}</span>
                {idx < step && <Check className="w-3 h-3 text-zinc-300" />}
              </div>
            ))}
          </div>
        </div>

        <div className="font-mono text-[10px] text-zinc-500">Debian 13 (trixie)</div>
      </aside>

      {/* Main Step Content */}
      <div className="flex-1 flex flex-col justify-between p-5 overflow-y-auto">
        {step === 0 && (
          <div className="space-y-3">
            <h2 className="text-sm font-semibold text-white">Welcome to the Chapri OS Installer</h2>
            <p className="text-zinc-400 leading-relaxed">
              This installs Debian 13 (Trixie) with ChapriShell, full mouse/keyboard/GPU drivers, and VirtualBox Guest Additions onto your disk or VirtualBox VDI.
            </p>
            <div className="p-3 rounded-lg bg-[#14171a] border border-[#262b31] font-mono text-[11px] space-y-1 text-zinc-300">
              <div>ISO Target: chapri-os-1.0-amd64.iso</div>
              <div>Bootloader: GRUB2 EFI / BIOS + Plymouth Chapri Splash</div>
              <div>Config File: /etc/calamares/settings.conf</div>
            </div>
          </div>
        )}

        {step === 1 && (
          <div className="space-y-3">
            <h2 className="text-sm font-semibold text-white">Keyboard & Input Layout</h2>
            <p className="text-zinc-400">Configured via Debian xserver-xorg-input-libinput and console-setup.</p>
            <div className="space-y-1.5">
              {['us (English US)', 'in (English India)', 'gb (English UK)', 'de (German)', 'es (Spanish)'].map(
                (kb) => (
                  <button
                    key={kb}
                    type="button"
                    onClick={() => setKeyboard(kb)}
                    className={`w-full px-3 py-2 rounded-lg border text-left font-mono text-[11px] ${
                      keyboard === kb
                        ? 'border-zinc-400 bg-[#1d2126] text-white'
                        : 'border-[#262b31] bg-[#14171a] text-zinc-300'
                    }`}
                  >
                    {kb}
                  </button>
                )
              )}
            </div>
          </div>
        )}

        {step === 2 && (
          <div className="space-y-3">
            <h2 className="text-sm font-semibold text-white">Storage & Disk Partitioning</h2>
            <div className="space-y-2">
              {[
                '/dev/sda — VirtualBox VBOX HARDDISK (32.0 GiB)',
                '/dev/nvme0n1 — PCIe NVMe SSD (256.0 GiB)',
              ].map((disk) => (
                <button
                  key={disk}
                  type="button"
                  onClick={() => setTargetDisk(disk)}
                  className={`w-full px-3 py-2.5 rounded-lg border text-left font-mono text-[11px] flex items-center gap-2 ${
                    targetDisk === disk
                      ? 'border-zinc-400 bg-[#1d2126] text-white'
                      : 'border-[#262b31] bg-[#14171a] text-zinc-300'
                  }`}
                >
                  <HardDrive className="w-3.5 h-3.5 shrink-0" />
                  <span>{disk}</span>
                </button>
              ))}
            </div>
            <div className="flex items-center gap-2 pt-2">
              <span className="text-zinc-400">Filesystem:</span>
              {(['ext4', 'btrfs'] as const).map((fs) => (
                <button
                  key={fs}
                  type="button"
                  onClick={() => setFsType(fs)}
                  className={`px-3 py-1 rounded border font-mono text-[11px] ${
                    fsType === fs
                      ? 'border-zinc-400 bg-[#1d2126] text-white'
                      : 'border-[#262b31] bg-[#14171a] text-zinc-400'
                  }`}
                >
                  {fs}
                </button>
              ))}
            </div>
          </div>
        )}

        {step === 3 && (
          <div className="space-y-3">
            <h2 className="text-sm font-semibold text-white">System User & Hostname</h2>
            <div className="space-y-2.5">
              <div>
                <label className="block text-[11px] text-zinc-400 mb-1">Username (sudo, input, vboxsf)</label>
                <input
                  type="text"
                  value={username}
                  onChange={(e) => setUsername(e.target.value)}
                  className="w-full rounded-lg border border-[#262b31] bg-[#08090a] px-3 py-1.5 font-mono text-xs text-white focus:outline-none"
                />
              </div>
              <div>
                <label className="block text-[11px] text-zinc-400 mb-1">Hostname</label>
                <input
                  type="text"
                  value={hostname}
                  onChange={(e) => setHostname(e.target.value)}
                  className="w-full rounded-lg border border-[#262b31] bg-[#08090a] px-3 py-1.5 font-mono text-xs text-white focus:outline-none"
                />
              </div>
            </div>
          </div>
        )}

        {step === 4 && (
          <div className="space-y-3.5">
            <h2 className="text-sm font-semibold text-white">
              {completed ? 'Installation Complete' : 'Ready to Install Chapri OS'}
            </h2>
            <div className="p-3 rounded-lg bg-[#14171a] border border-[#262b31] font-mono text-[11px] space-y-1 text-zinc-300">
              <div>Target Disk: {targetDisk} ({fsType})</div>
              <div>Keyboard: {keyboard}</div>
              <div>Account: {username}@{hostname}</div>
            </div>

            {(installing || completed) && (
              <div className="space-y-1.5">
                <div className="flex justify-between font-mono text-[11px]">
                  <span className="text-zinc-400">
                    {completed ? 'Unpacked squashfs & configured GRUB2.' : 'Installing Debian base & drivers...'}
                  </span>
                  <span className="text-white tabular-nums">{progress}%</span>
                </div>
                <div className="w-full h-1.5 bg-[#08090a] rounded overflow-hidden">
                  <div className="h-full bg-zinc-200 transition-all duration-200" style={{ width: `${progress}%` }} />
                </div>
              </div>
            )}

            <div className="pt-2">
              <a
                href="/api/distro/download"
                download="chapri-os-debian-distro.tar.gz"
                className="inline-flex items-center gap-1.5 px-3 py-1.5 rounded-lg bg-[#14171a] hover:bg-[#1d2126] border border-[#262b31] text-[11px] text-zinc-200"
              >
                <Download className="w-3.5 h-3.5" />
                <span>Download Full Distro ISO Builder (.tar.gz)</span>
              </a>
            </div>
          </div>
        )}

        {/* Navigation Footer */}
        <div className="flex items-center justify-between border-t border-[#262b31] pt-3 mt-4">
          <button
            type="button"
            disabled={step === 0 || installing}
            onClick={() => setStep((s) => Math.max(0, s - 1))}
            className="px-3 py-1.5 rounded-lg bg-[#14171a] hover:bg-[#1d2126] border border-[#262b31] disabled:opacity-40 text-[11px]"
          >
            Back
          </button>

          {step < 4 ? (
            <button
              type="button"
              onClick={() => setStep((s) => Math.min(4, s + 1))}
              className="px-4 py-1.5 rounded-lg bg-zinc-100 hover:bg-white text-[#08090a] font-medium text-[11px]"
            >
              Next
            </button>
          ) : (
            <button
              type="button"
              disabled={installing || completed}
              onClick={startInstall}
              className="px-4 py-1.5 rounded-lg bg-zinc-100 hover:bg-white text-[#08090a] font-medium text-[11px] disabled:opacity-50"
            >
              {completed ? 'Installed ✓' : installing ? 'Installing...' : 'Run Install Preview'}
            </button>
          )}
        </div>
      </div>
    </div>
  );
}
