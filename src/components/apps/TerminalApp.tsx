import React, { useEffect, useRef, useState } from 'react';
import { DEBIAN_DRIVERS } from '../../data/packages';
import { AptPackage, FsNode, ThemeToneId } from '../../types/os';

interface TerminalLine {
  id: number;
  type: 'input' | 'output' | 'highlight' | 'error';
  text: string;
}

interface TerminalAppProps {
  fs: FsNode[];
  packages: AptPackage[];
  kernel: string;
  cpuCores: number;
  totalMemGb: string;
  onTogglePackage: (name: string, install: boolean) => void;
  onChangeTheme: (tone: ThemeToneId) => void;
  onCreateFile: (path: string, content?: string) => void;
  onCreateFolder: (path: string) => void;
  onDeleteNode: (path: string) => void;
}

const HOST_EXEC_COMMANDS = new Set([
  'uname',
  'id',
  'whoami',
  'hostname',
  'uptime',
  'free',
  'df',
  'date',
  'lscpu',
  'ps',
  'dpkg',
]);

function resolveVirtualPath(cwd: string, target: string): string {
  if (!target || target === '~') return '/Workspace';
  const raw = target.startsWith('/') ? target : `${cwd === '/' ? '' : cwd}/${target}`;
  const parts = raw.split('/').filter(Boolean);
  const stack: string[] = [];
  for (const part of parts) {
    if (part === '.') continue;
    if (part === '..') stack.pop();
    else stack.push(part);
  }
  return '/' + stack.join('/');
}

export function TerminalApp({
  fs,
  packages,
  kernel,
  cpuCores,
  totalMemGb,
  onTogglePackage,
  onChangeTheme,
  onCreateFile,
  onCreateFolder,
  onDeleteNode,
}: TerminalAppProps) {
  const [cwd, setCwd] = useState('/Workspace');
  const [input, setInput] = useState('');
  const [history, setHistory] = useState<string[]>([]);
  const [historyIdx, setHistoryIdx] = useState(-1);
  const [lines, setLines] = useState<TerminalLine[]>([
    {
      id: 1,
      type: 'highlight',
      text: `CHAPRI OS // Debian 13 (Trixie) Shell (Linux ${kernel})`,
    },
    {
      id: 2,
      type: 'output',
      text: "Type 'help' for commands (cd, ls, mkdir, touch, rm, cat, dpkg, uname -a, free, lsmod, xinput, apt).",
    },
  ]);

  const containerRef = useRef<HTMLDivElement>(null);
  const inputRef = useRef<HTMLInputElement>(null);
  const seq = useRef(3);

  useEffect(() => {
    containerRef.current?.scrollTo({ top: containerRef.current.scrollHeight });
  }, [lines]);

  const push = (entries: Omit<TerminalLine, 'id'>[]) => {
    setLines((prev) => [...prev, ...entries.map((e) => ({ ...e, id: seq.current++ }))]);
  };

  const runCommand = async (raw: string) => {
    const trimmed = raw.trim();
    push([{ type: 'input', text: `chapri@chapri-os:${cwd}$ ${raw}` }]);
    if (!trimmed) return;

    setHistory((prev) => [trimmed, ...prev]);
    setHistoryIdx(-1);

    const parts = trimmed.split(/\s+/);
    const cmd = parts[0].toLowerCase();
    const args = parts.slice(1);

    if (HOST_EXEC_COMMANDS.has(cmd)) {
      try {
        const res = await fetch('/api/terminal/exec', {
          method: 'POST',
          headers: { 'Content-Type': 'application/json' },
          body: JSON.stringify({ command: trimmed }),
        });
        if (res.ok) {
          const data = await res.json();
          if (data?.output) {
            push([{ type: 'output', text: data.output }]);
            return;
          }
        }
      } catch {
        // Fallback below if offline
      }
    }

    switch (cmd) {
      case 'clear':
        setLines([]);
        return;

      case 'help':
        push([
          {
            type: 'output',
            text: [
              'sysinfo / neofetch      Live Chapri OS & Linux host specs',
              'ls / cd / pwd           Navigate real persisted workspace directories',
              'mkdir / touch / rm      Create or delete real folders & files on disk',
              'cat <file>              Read file contents (e.g. cat chapri_distro_spec.md)',
              'dpkg / lscpu / ps       Live Debian packages, CPU topology, & processes',
              'uname -a / free / df    Execute live Linux kernel diagnostics',
              'lsmod / xinput          Debian kernel drivers & libinput mouse/keyboard',
              'lspci / lsblk           Inspect VirtualBox PCI & AHCI NVMe storage',
              'apt list | install      Manage Debian .deb packages',
              'theme <tone>            obsidian | slate | titanium | gunmetal',
              'clear                   Clear terminal buffer',
            ].join('\n'),
          },
        ]);
        return;

      case 'pwd':
        push([{ type: 'output', text: cwd }]);
        return;

      case 'cd': {
        const target = resolveVirtualPath(cwd, args[0] || '/Workspace');
        const node = fs.find((n) => n.path === target && n.type === 'dir');
        if (!node) {
          push([{ type: 'error', text: `bash: cd: ${args[0]}: No such directory` }]);
        } else {
          setCwd(target);
        }
        return;
      }

      case 'ls': {
        const targetArg = args.find((a) => !a.startsWith('-'));
        const dirPath = targetArg ? resolveVirtualPath(cwd, targetArg) : cwd;
        const children = fs.filter(
          (n) => n.path !== dirPath && (n.path.slice(0, n.path.lastIndexOf('/')) || '/') === dirPath
        );
        if (args.some((a) => a.includes('l'))) {
          push([
            {
              type: 'output',
              text: children
                .map(
                  (c) =>
                    `${c.permissions}  ${c.owner.padEnd(7)} ${c.size.padStart(8)} ${c.modifiedAt} ${
                      c.type === 'dir' ? `${c.name}/` : c.name
                    }`
                )
                .join('\n'),
            },
          ]);
        } else {
          push([
            {
              type: 'output',
              text: children.map((c) => (c.type === 'dir' ? `${c.name}/` : c.name)).join('  '),
            },
          ]);
        }
        return;
      }

      case 'mkdir': {
        if (!args[0]) {
          push([{ type: 'error', text: 'mkdir: missing operand' }]);
          return;
        }
        const target = resolveVirtualPath(cwd, args[0]);
        onCreateFolder(target);
        return;
      }

      case 'touch': {
        if (!args[0]) {
          push([{ type: 'error', text: 'touch: missing file operand' }]);
          return;
        }
        const target = resolveVirtualPath(cwd, args[0]);
        onCreateFile(target, '');
        return;
      }

      case 'rm': {
        const clean = args.find((a) => !a.startsWith('-'));
        if (!clean) {
          push([{ type: 'error', text: 'rm: missing operand' }]);
          return;
        }
        const target = resolveVirtualPath(cwd, clean);
        onDeleteNode(target);
        return;
      }

      case 'echo':
        push([{ type: 'output', text: args.join(' ') }]);
        return;

      case 'sysinfo':
      case 'neofetch':
        push([
          {
            type: 'highlight',
            text: [
              'SYSTEM:   Chapri OS 1.0 (Debian GNU/Linux 13 trixie) x86_64',
              `KERNEL:   ${kernel}`,
              `CPU:      ${cpuCores}-Core x86_64 Host`,
              `MEMORY:   ${totalMemGb} GiB`,
              'INPUT:    xserver-xorg-input-libinput + evdev + psmouse + atkbd',
              'VM GUEST: VirtualBox Guest Additions 7.0.20 (VMSVGA / vboxsf)',
              'BUILD:    .github/workflows/build-chapri-iso.yml + distro/build-iso.sh',
            ].join('\n'),
          },
        ]);
        return;

      case 'cat': {
        const target = args[0];
        if (!target) {
          push([{ type: 'error', text: 'Usage: cat <filename>' }]);
          return;
        }
        const full = resolveVirtualPath(cwd, target);
        const match = fs.find(
          (f) => f.type === 'file' && (f.path === full || f.name.toLowerCase() === target.toLowerCase())
        );
        if (!match) {
          push([{ type: 'error', text: `cat: ${target}: No such file in filesystem` }]);
        } else {
          push([{ type: 'output', text: match.content || '' }]);
        }
        return;
      }

      case 'lsmod':
        push([
          {
            type: 'output',
            text: [
              'Module                  Size  Used by',
              ...DEBIAN_DRIVERS.map(
                (d) => `${d.module.padEnd(22)}  49152  1 ${d.package} [${d.status}]`
              ),
            ].join('\n'),
          },
        ]);
        return;

      case 'xinput':
        push([
          {
            type: 'output',
            text: [
              '⎡ Virtual core pointer                    id=2   [master pointer  (3)]',
              '⎜   ↳ VirtualBox USB Tablet               id=8   [slave  pointer  (2)] (libinput)',
              '⎜   ↳ ImPS/2 Generic Wheel Mouse          id=9   [slave  pointer  (2)] (psmouse)',
              '⎜   ↳ SynPS/2 Synaptics TouchPad          id=10  [slave  pointer  (2)] (synaptics)',
              '⎣ Virtual core keyboard                   id=3   [master keyboard (2)]',
              '    ↳ AT Translated Set 2 keyboard        id=11  [slave  keyboard (3)] (atkbd)',
              '    ↳ USB HID Keyboard                    id=12  [slave  keyboard (3)] (usbhid)',
            ].join('\n'),
          },
        ]);
        return;

      case 'lspci':
        push([
          {
            type: 'output',
            text: [
              '00:00.0 Host bridge: Intel Corporation 440FX - 82441FX PMC',
              '00:02.0 VGA compatible controller: VMware SVGA II Adapter (vboxvideo / vmwgfx)',
              '00:03.0 Ethernet controller: Intel Corporation 82540EM Gigabit Ethernet (e1000)',
              '00:04.0 System peripheral: InnoTek Systemberatung GmbH VirtualBox Guest Service (vboxguest)',
              '00:0d.0 SATA controller: Intel Corporation 82801HM/HEM SATA Controller [AHCI]',
            ].join('\n'),
          },
        ]);
        return;

      case 'lsblk':
        push([
          {
            type: 'output',
            text: [
              'NAME   MAJ:MIN RM  SIZE RO TYPE MOUNTPOINTS',
              'sda      8:0    0   32G  0 disk',
              '├─sda1   8:1    0  512M  0 part /boot/efi',
              '└─sda2   8:2    0 31.5G  0 part /',
              'sr0     11:0    1  1.4G  0 rom  /run/live/medium (chapri-os-1.0-amd64.iso)',
            ].join('\n'),
          },
        ]);
        return;

      case 'theme': {
        const tone = (args[0] || '').toLowerCase();
        if (tone === 'obsidian' || tone === 'slate' || tone === 'gunmetal' || tone === 'titanium') {
          onChangeTheme(tone);
          push([{ type: 'output', text: `Monochrome accent tone set to '${tone}'.` }]);
        } else {
          push([{ type: 'error', text: 'Usage: theme [obsidian | slate | gunmetal | titanium]' }]);
        }
        return;
      }

      case 'apt':
      case 'apt-get': {
        const sub = args[0];
        const pkgName = args[1];
        if (sub === 'list') {
          push([
            {
              type: 'output',
              text: packages
                .map((p) => `${p.name}/trixie ${p.version} amd64 ${p.installed ? '[installed]' : ''}`)
                .join('\n'),
            },
          ]);
        } else if (sub === 'update') {
          push([
            {
              type: 'output',
              text: 'Hit:1 http://deb.debian.org/debian trixie InRelease\nReading package lists... Done',
            },
          ]);
        } else if (sub === 'install' && pkgName) {
          const pkg = packages.find((p) => p.name === pkgName);
          if (!pkg) {
            push([{ type: 'error', text: `E: Unable to locate package ${pkgName}` }]);
          } else {
            onTogglePackage(pkg.name, true);
            push([{ type: 'highlight', text: `Setting up ${pkg.name} (${pkg.version}) ... Done.` }]);
          }
        } else if (sub === 'remove' && pkgName) {
          const pkg = packages.find((p) => p.name === pkgName);
          if (!pkg) {
            push([{ type: 'error', text: `E: Package '${pkgName}' not found.` }]);
          } else {
            onTogglePackage(pkg.name, false);
            push([{ type: 'output', text: `Purged ${pkg.name} (${pkg.version}).` }]);
          }
        } else {
          push([{ type: 'output', text: 'Usage: apt [list | update | install <pkg> | remove <pkg>]' }]);
        }
        return;
      }

      default:
        push([{ type: 'error', text: `sh: command not found: ${cmd}. Type 'help' for commands.` }]);
    }
  };

  return (
    <div
      ref={containerRef}
      onClick={() => inputRef.current?.focus()}
      className="h-full bg-[#08090a] p-4 font-mono text-xs text-zinc-300 overflow-y-auto flex flex-col justify-between selectable cursor-text"
    >
      <div className="space-y-1.5 leading-relaxed">
        {lines.map((line) => (
          <pre
            key={line.id}
            className={`whitespace-pre-wrap break-words font-mono ${
              line.type === 'input' || line.type === 'highlight'
                ? 'text-zinc-100'
                : line.type === 'error'
                ? 'text-zinc-500'
                : 'text-zinc-400'
            }`}
          >
            {line.text}
          </pre>
        ))}
      </div>

      <div className="flex items-center space-x-2 pt-2.5 mt-2 border-t border-[#262b31]">
        <span className="text-zinc-100 font-medium shrink-0">chapri@chapri-os:{cwd}$</span>
        <input
          ref={inputRef}
          type="text"
          autoFocus
          value={input}
          onChange={(e) => setInput(e.target.value)}
          onKeyDown={(e) => {
            if (e.key === 'Enter') {
              void runCommand(input);
              setInput('');
            } else if (e.key === 'ArrowUp' && history.length > 0) {
              e.preventDefault();
              const idx = Math.min(history.length - 1, historyIdx + 1);
              setHistoryIdx(idx);
              setInput(history[idx]);
            } else if (e.key === 'ArrowDown') {
              e.preventDefault();
              if (historyIdx > 0) {
                const idx = historyIdx - 1;
                setHistoryIdx(idx);
                setInput(history[idx]);
              } else {
                setHistoryIdx(-1);
                setInput('');
              }
            }
          }}
          spellCheck={false}
          autoComplete="off"
          className="w-full bg-transparent text-white outline-none font-mono text-xs caret-zinc-200"
        />
      </div>
    </div>
  );
}
