import React, { useState } from 'react';
import { ArrowLeft, ArrowRight, ExternalLink, Globe, RotateCw } from 'lucide-react';

interface Bookmark {
  title: string;
  url: string;
  body: string;
}

const LOCAL_DOCS: Bookmark[] = [
  {
    title: 'Chapri OS Handbook',
    url: 'chapri://handbook',
    body: `Chapri OS 1.0 (Debian 13 Trixie)

A minimal, high-contrast Debian Linux workstation distribution built around the ChapriShell matte desktop.

Key Architecture:
• Kernel: Linux 6.12 amd64 with udev + libinput + evdev input stack
• Package Manager: APT & dpkg (Debian Trixie + Chapri OS repo)
• Virtualization: Native VirtualBox Guest Additions (vboxguest, vboxsf, vboxvideo, VMSVGA)
• Boot & Install: GRUB2, Plymouth circular splash, and Calamares Debian Installer`,
  },
  {
    title: 'Debian Driver Matrix',
    url: 'chapri://drivers',
    body: `Pre-configured Hardware & Input Drivers

1. Mouse & Touchpad: xserver-xorg-input-libinput, xserver-xorg-input-evdev, xserver-xorg-input-synaptics, psmouse
2. Keyboards: atkbd, usbhid, hid_generic, keyboard-configuration
3. Display & GPU: xserver-xorg-video-all, intel, amdgpu, nouveau, vmware, vesa
4. VirtualBox: virtualbox-guest-x11, virtualbox-guest-utils, bidirectional clipboard & auto-resize`,
  },
  {
    title: 'GitHub & VirtualBox Build',
    url: 'chapri://build-iso',
    body: `Automated ISO & .deb Compilation

1. Push repository to GitHub (triggers .github/workflows/build-chapri-iso.yml)
2. GitHub Actions builds chapri-os-desktop_1.0.0_amd64.deb and chapri-os-1.0-amd64.iso
3. Run ./distro/virtualbox/chapri-os-vbox.sh <path-to-iso> to create and boot the VirtualBox VM.`,
  },
];

export function BrowserApp() {
  const [urlInput, setUrlInput] = useState('chapri://handbook');
  const [activeUrl, setActiveUrl] = useState('chapri://handbook');
  const [history, setHistory] = useState<string[]>(['chapri://handbook']);
  const [histIdx, setHistIdx] = useState(0);

  const navigate = (target: string) => {
    const trimmed = target.trim();
    if (!trimmed) return;
    const normalized =
      trimmed.startsWith('chapri://') || trimmed.startsWith('http://') || trimmed.startsWith('https://')
        ? trimmed
        : `https://${trimmed}`;
    const nextHist = [...history.slice(0, histIdx + 1), normalized];
    setHistory(nextHist);
    setHistIdx(nextHist.length - 1);
    setActiveUrl(normalized);
    setUrlInput(normalized);
  };

  const handleSubmit = (e: React.FormEvent) => {
    e.preventDefault();
    navigate(urlInput);
  };

  const doc = LOCAL_DOCS.find((d) => d.url === activeUrl);

  return (
    <div className="flex h-full flex-col bg-[#08090a] text-zinc-200 text-xs">
      {/* Navigation Bar */}
      <div className="flex items-center gap-2 border-b border-[#262b31] bg-[#0a0b0d] px-3 py-2">
        <button
          type="button"
          disabled={histIdx <= 0}
          onClick={() => {
            const idx = histIdx - 1;
            setHistIdx(idx);
            setActiveUrl(history[idx]);
            setUrlInput(history[idx]);
          }}
          className="p-1.5 rounded hover:bg-[#1d2126] disabled:opacity-30 text-zinc-400 hover:text-white"
        >
          <ArrowLeft className="w-3.5 h-3.5" />
        </button>
        <button
          type="button"
          disabled={histIdx >= history.length - 1}
          onClick={() => {
            const idx = histIdx + 1;
            setHistIdx(idx);
            setActiveUrl(history[idx]);
            setUrlInput(history[idx]);
          }}
          className="p-1.5 rounded hover:bg-[#1d2126] disabled:opacity-30 text-zinc-400 hover:text-white"
        >
          <ArrowRight className="w-3.5 h-3.5" />
        </button>
        <button
          type="button"
          onClick={() => setActiveUrl(activeUrl)}
          className="p-1.5 rounded hover:bg-[#1d2126] text-zinc-400 hover:text-white"
        >
          <RotateCw className="w-3.5 h-3.5" />
        </button>

        <form onSubmit={handleSubmit} className="flex-1 flex items-center">
          <input
            type="text"
            value={urlInput}
            onChange={(e) => setUrlInput(e.target.value)}
            className="w-full rounded-lg border border-[#262b31] bg-[#14171a] px-3 py-1 font-mono text-[11px] text-zinc-200 focus:border-zinc-500 focus:outline-none"
          />
        </form>
      </div>

      {/* Bookmarks */}
      <div className="flex items-center gap-2 border-b border-[#262b31] bg-[#0e1012] px-3 py-1.5 overflow-x-auto">
        {LOCAL_DOCS.map((item) => (
          <button
            key={item.url}
            type="button"
            onClick={() => navigate(item.url)}
            className={`px-2 py-0.5 rounded text-[11px] whitespace-nowrap transition-colors ${
              activeUrl === item.url
                ? 'bg-[#1d2126] text-white font-medium'
                : 'text-zinc-400 hover:text-zinc-200'
            }`}
          >
            {item.title}
          </button>
        ))}
      </div>

      {/* Viewport */}
      <div className="flex-1 overflow-y-auto p-6 bg-[#08090a]">
        {doc ? (
          <div className="max-w-xl mx-auto space-y-4">
            <div className="flex items-center gap-3 pb-3 border-b border-[#262b31]">
              <img
                src="/assets/chapri-circle-logo.png"
                alt="Chapri OS"
                referrerPolicy="no-referrer"
                className="w-8 h-8 object-contain"
              />
              <div>
                <h2 className="text-sm font-semibold text-white">{doc.title}</h2>
                <div className="font-mono text-[10px] text-zinc-500">{doc.url}</div>
              </div>
            </div>
            <pre className="whitespace-pre-wrap font-sans text-xs leading-relaxed text-zinc-300">
              {doc.body}
            </pre>
          </div>
        ) : (
          <div className="h-full flex flex-col items-center justify-center text-center gap-3 max-w-md mx-auto">
            <Globe className="w-8 h-8 text-zinc-500" />
            <div className="font-mono text-xs text-zinc-200">{activeUrl}</div>
            <p className="text-[11px] text-zinc-500">
              External sites cannot be embedded inside a sandboxed preview frame. On the compiled Debian ISO, Chromium runs natively with full internet access.
            </p>
            <a
              href={activeUrl}
              target="_blank"
              rel="noreferrer"
              className="px-3 py-1.5 rounded-lg bg-[#14171a] hover:bg-[#1d2126] border border-[#262b31] text-[11px] text-zinc-200 flex items-center gap-1.5"
            >
              <ExternalLink className="w-3 h-3" /> Open in External Tab
            </a>
          </div>
        )}
      </div>
    </div>
  );
}
