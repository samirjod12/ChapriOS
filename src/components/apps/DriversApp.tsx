import { useState } from 'react';
import { Check, Copy, Cpu, Download, GitBranch, HardDrive, Keyboard, Mouse } from 'lucide-react';
import { OS_LOCALES } from '../../data/locales';
import { DEBIAN_DRIVERS } from '../../data/packages';
import { OsLanguage } from '../../types/os';

interface DriversAppProps {
  language: OsLanguage;
}

export function DriversApp({ language }: DriversAppProps) {
  const [filter, setFilter] = useState<'all' | 'input' | 'virtualbox' | 'display' | 'storage' | 'network'>('all');
  const [mouseCoords, setMouseCoords] = useState({ x: 0, y: 0, button: 'Idle' });
  const [lastKey, setLastKey] = useState('Press any key');
  const [copiedKey, setCopiedKey] = useState<string | null>(null);

  const t = OS_LOCALES[language];

  const categories: { id: typeof filter; label: string }[] = [
    { id: 'all', label: t.drivers.all },
    { id: 'input', label: t.drivers.input },
    { id: 'virtualbox', label: t.drivers.virtualbox },
    { id: 'display', label: t.drivers.display },
    { id: 'storage', label: t.drivers.storage },
    { id: 'network', label: t.drivers.network },
  ];

  const visibleDrivers =
    filter === 'all' ? DEBIAN_DRIVERS : DEBIAN_DRIVERS.filter((d) => d.category === filter);

  const copyCommand = (id: string, text: string) => {
    navigator.clipboard?.writeText(text);
    setCopiedKey(id);
    setTimeout(() => setCopiedKey(null), 1400);
  };

  return (
    <div className="p-4 space-y-4 text-xs overflow-y-auto h-full bg-[#0e1012]">
      {/* Header Summary + Real Distro Download */}
      <div className="p-3.5 rounded-lg bg-[#14171a] border border-[#262b31] flex flex-col sm:flex-row sm:items-center justify-between gap-3">
        <div>
          <h2 className="text-xs font-semibold text-zinc-100">{t.drivers.title}</h2>
          <p className="text-[11px] text-zinc-400 mt-0.5">{t.drivers.subtitle}</p>
        </div>
        <a
          href="/api/distro/download"
          download="chapri-os-debian-distro.tar.gz"
          className="px-3 py-1.5 rounded-lg bg-zinc-100 hover:bg-white text-[#08090a] font-medium text-[11px] flex items-center gap-1.5 shrink-0 transition-colors"
        >
          <Download className="w-3.5 h-3.5" />
          <span>Download Distro Source (.tar.gz)</span>
        </a>
      </div>

      {/* Live Mouse & Keyboard Driver Verifier */}
      <div
        tabIndex={0}
        onMouseMove={(e) => {
          const rect = e.currentTarget.getBoundingClientRect();
          setMouseCoords((prev) => ({
            ...prev,
            x: Math.round(e.clientX - rect.left),
            y: Math.round(e.clientY - rect.top),
          }));
        }}
        onMouseDown={(e) => {
          const btn = e.button === 0 ? 'Left Click' : e.button === 2 ? 'Right Click' : 'Middle Click';
          setMouseCoords((prev) => ({ ...prev, button: btn }));
        }}
        onKeyDown={(e) => {
          e.preventDefault();
          setLastKey(`${e.key === ' ' ? 'Space' : e.key} (${e.code})`);
        }}
        className="p-3.5 rounded-lg bg-[#08090a] border border-[#262b31] focus:border-zinc-400 outline-none space-y-2.5"
      >
        <div className="flex items-center justify-between">
          <span className="font-mono text-[10px] uppercase tracking-wider text-zinc-300 flex items-center gap-1.5">
            <Cpu className="w-3.5 h-3.5" /> {t.drivers.inputTestTitle}
          </span>
          <span className="text-[10px] font-mono text-zinc-500">libinput / evdev / VBoxTablet</span>
        </div>
        <p className="text-[11px] text-zinc-500">{t.drivers.inputTestHint}</p>
        <div className="grid grid-cols-1 sm:grid-cols-2 gap-2.5 pt-1 font-mono text-[11px]">
          <div className="p-2.5 rounded bg-[#14171a] border border-[#262b31] flex items-center justify-between">
            <span className="flex items-center gap-2 text-zinc-400">
              <Mouse className="w-3.5 h-3.5 text-zinc-300" /> psmouse / usbtablet
            </span>
            <span className="text-zinc-100 tabular-nums">
              X:{mouseCoords.x} Y:{mouseCoords.y} · {mouseCoords.button}
            </span>
          </div>
          <div className="p-2.5 rounded bg-[#14171a] border border-[#262b31] flex items-center justify-between">
            <span className="flex items-center gap-2 text-zinc-400">
              <Keyboard className="w-3.5 h-3.5 text-zinc-300" /> atkbd / usbhid
            </span>
            <span className="text-zinc-100 truncate max-w-[160px]">{lastKey}</span>
          </div>
        </div>
      </div>

      {/* Kernel Driver Modules Table */}
      <div className="rounded-lg bg-[#14171a] border border-[#262b31] overflow-hidden">
        <div className="px-3 py-2 bg-[#0a0b0d] border-b border-[#262b31] flex items-center gap-1.5 overflow-x-auto">
          {categories.map((cat) => (
            <button
              key={cat.id}
              type="button"
              onClick={() => setFilter(cat.id)}
              className={`px-2 py-1 rounded text-[10px] font-mono whitespace-nowrap transition-colors ${
                filter === cat.id
                  ? 'bg-[#1d2126] text-white border border-zinc-600/60'
                  : 'text-zinc-400 hover:text-zinc-200 border border-transparent'
              }`}
            >
              {cat.label}
            </button>
          ))}
        </div>

        <div className="divide-y divide-[#262b31] font-mono text-[11px]">
          {visibleDrivers.map((drv) => (
            <div
              key={drv.module}
              className="px-3 py-2.5 flex items-center justify-between gap-3 hover:bg-[#1d2126]/50"
            >
              <div className="min-w-0">
                <div className="text-zinc-100 font-medium">{drv.module}</div>
                <div className="text-[10px] text-zinc-400 truncate">
                  {drv.device} · {drv.package}
                </div>
              </div>
              <span className="px-2 py-0.5 rounded bg-[#08090a] border border-[#262b31] text-[10px] text-zinc-200 shrink-0">
                {t.drivers.loaded}
              </span>
            </div>
          ))}
        </div>
      </div>

      {/* GitHub Compile & VirtualBox Automation Commands */}
      <div className="grid grid-cols-1 sm:grid-cols-2 gap-3">
        <div className="p-3 rounded-lg bg-[#14171a] border border-[#262b31] space-y-2">
          <div className="flex items-center justify-between">
            <span className="font-medium text-zinc-200 flex items-center gap-1.5">
              <GitBranch className="w-3.5 h-3.5 text-zinc-400" /> {t.drivers.githubTitle}
            </span>
            <button
              type="button"
              onClick={() => copyCommand('gh', 'sudo ./distro/build-iso.sh')}
              className="text-[10px] font-mono text-zinc-400 hover:text-white flex items-center gap-1"
            >
              {copiedKey === 'gh' ? <Check className="w-3 h-3" /> : <Copy className="w-3 h-3" />}
              {copiedKey === 'gh' ? 'Copied' : 'Copy'}
            </button>
          </div>
          <pre className="p-2 rounded bg-[#08090a] border border-[#262b31] font-mono text-[10px] text-zinc-300 overflow-x-auto">
{`.github/workflows/build-chapri-iso.yml
sudo ./distro/build-iso.sh`}
          </pre>
        </div>

        <div className="p-3 rounded-lg bg-[#14171a] border border-[#262b31] space-y-2">
          <div className="flex items-center justify-between">
            <span className="font-medium text-zinc-200 flex items-center gap-1.5">
              <HardDrive className="w-3.5 h-3.5 text-zinc-400" /> {t.drivers.vboxTitle}
            </span>
            <button
              type="button"
              onClick={() =>
                copyCommand('vb', './distro/virtualbox/chapri-os-vbox.sh distro/build/chapri-os-1.0-amd64.iso')
              }
              className="text-[10px] font-mono text-zinc-400 hover:text-white flex items-center gap-1"
            >
              {copiedKey === 'vb' ? <Check className="w-3 h-3" /> : <Copy className="w-3 h-3" />}
              {copiedKey === 'vb' ? 'Copied' : 'Copy'}
            </button>
          </div>
          <pre className="p-2 rounded bg-[#08090a] border border-[#262b31] font-mono text-[10px] text-zinc-300 overflow-x-auto">
{`./distro/virtualbox/chapri-os-vbox.sh
VBoxManage startvm "ChapriOS-Debian64"`}
          </pre>
        </div>
      </div>
    </div>
  );
}
