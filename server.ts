import express from 'express';
import fs from 'fs';
import os from 'os';
import path from 'path';
import { execFile, spawn } from 'child_process';
import { promisify } from 'util';

const execFileAsync = promisify(execFile);
const ROOT_DIR = process.cwd();
const HOME_ROOT = path.join(ROOT_DIR, 'chapri-home');
const PORT = Number(process.env.PORT || 3000);

function ensureWorkspaceSeed() {
  const dirs = ['Workspace', 'Documents', 'Drivers', 'System'];
  for (const d of dirs) {
    fs.mkdirSync(path.join(HOME_ROOT, d), { recursive: true });
  }

  const seedFiles: Array<[string, string]> = [
    [
      'Workspace/chapri_distro_spec.md',
      `# Chapri OS 1.0 — Debian 13 (Trixie) Architecture\n\n1. Base System: Debian GNU/Linux 13 (trixie) amd64\n2. Input Drivers: xserver-xorg-input-libinput + evdev + psmouse + atkbd + usbhid\n3. VirtualBox Support: virtualbox-guest-x11, vboxguest, vboxsf, vboxvideo, VMSVGA\n4. GitHub CI ISO Build: .github/workflows/build-chapri-iso.yml\n`,
    ],
    [
      'Workspace/chapri_brief.md',
      `# Chapri OS Debian Architecture Brief\n\n## Build & Distribution Targets\n- Base: Debian GNU/Linux 13 (trixie) amd64\n- Input Drivers: libinput, evdev, synaptics, psmouse, atkbd, usbhid\n- VirtualBox Support: virtualbox-guest-x11, virtualbox-guest-utils, VMSVGA 3D\n- CI Compilation: .github/workflows/build-chapri-iso.yml -> chapri-os-1.0-amd64.iso\n`,
    ],
    [
      'Documents/Debian_Release_Notes.txt',
      `CHAPRI OS 1.0 (DEBIAN TRIXIE BASE)\n\n- Preinstalled Debian input drivers: libinput, evdev, synaptics, psmouse, atkbd, usbhid.\n- VirtualBox Guest Additions enabled out of the box (VBoxService + VBoxClient).\n- Automated GitHub Actions ISO & .deb compilation via .github/workflows/build-chapri-iso.yml.\n`,
    ],
  ];

  for (const [rel, content] of seedFiles) {
    const abs = path.join(HOME_ROOT, rel);
    if (!fs.existsSync(abs)) {
      fs.writeFileSync(abs, content, 'utf8');
    }
  }

  // Mirror real distro driver/build files into Workspace/Drivers/System for live inspection
  const copyMirrors: Array<[string, string]> = [
    ['distro/build-iso.sh', 'Workspace/build-iso.sh'],
    ['distro/virtualbox/chapri-os-vbox.sh', 'Workspace/chapri-os-vbox.sh'],
    ['distro/config/includes.chroot/etc/X11/xorg.conf.d/40-libinput.conf', 'Drivers/40-libinput.conf'],
    ['distro/config/includes.chroot/etc/modules-load.d/chapri-drivers.conf', 'Drivers/chapri-drivers.conf'],
    ['distro/config/package-lists/chapri-drivers.list.chroot', 'System/chapri-drivers.list'],
  ];

  for (const [srcRel, dstRel] of copyMirrors) {
    const srcAbs = path.join(ROOT_DIR, srcRel);
    const dstAbs = path.join(HOME_ROOT, dstRel);
    if (fs.existsSync(srcAbs) && !fs.existsSync(dstAbs)) {
      fs.copyFileSync(srcAbs, dstAbs);
    }
  }
}

let prevCpuTotals: { idle: number; total: number } | null = null;

function sampleCpuPercent(): number {
  const cpus = os.cpus();
  let idle = 0;
  let total = 0;
  for (const c of cpus) {
    idle += c.times.idle;
    total += c.times.user + c.times.nice + c.times.sys + c.times.irq + c.times.idle;
  }
  if (!prevCpuTotals) {
    prevCpuTotals = { idle, total };
    return Math.min(98, Math.max(4, Math.round(os.loadavg()[0] * 12 + 8)));
  }
  const idleDiff = idle - prevCpuTotals.idle;
  const totalDiff = total - prevCpuTotals.total;
  prevCpuTotals = { idle, total };
  if (totalDiff <= 0) return 8;
  return Math.min(100, Math.max(1, Math.round(((totalDiff - idleDiff) / totalDiff) * 100)));
}

function collectHomeTree() {
  const nodes: Array<{
    name: string;
    path: string;
    type: 'dir' | 'file';
    content?: string;
    size: string;
    fileType: string;
    modifiedAt: string;
    permissions: string;
    owner: string;
  }> = [
    {
      name: '/',
      path: '/',
      type: 'dir',
      size: '4.0 KB',
      fileType: 'Directory',
      modifiedAt: new Date().toISOString().slice(0, 16).replace('T', ' '),
      permissions: 'drwxr-xr-x',
      owner: 'root',
    },
  ];

  const walk = (absDir: string, virtualDir: string) => {
    const entries = fs.readdirSync(absDir, { withFileTypes: true });
    for (const entry of entries) {
      const absPath = path.join(absDir, entry.name);
      const virtPath = `${virtualDir === '/' ? '' : virtualDir}/${entry.name}`;
      const stat = fs.statSync(absPath);
      const mod = stat.mtime.toISOString().slice(0, 16).replace('T', ' ');

      if (entry.isDirectory()) {
        nodes.push({
          name: entry.name,
          path: virtPath,
          type: 'dir',
          size: '4.0 KB',
          fileType: 'Directory',
          modifiedAt: mod,
          permissions: 'drwxr-xr-x',
          owner: 'chapri',
        });
        walk(absPath, virtPath);
      } else {
        const ext = path.extname(entry.name);
        const fileType =
          ext === '.md'
            ? 'Markdown'
            : ext === '.sh'
            ? 'Shell Script'
            : ext === '.conf'
            ? 'Config'
            : ext === '.list'
            ? 'APT List'
            : 'Document';
        const sizeLabel =
          stat.size >= 1024 ? `${(stat.size / 1024).toFixed(1)} KB` : `${stat.size} B`;
        nodes.push({
          name: entry.name,
          path: virtPath,
          type: 'file',
          content: fs.readFileSync(absPath, 'utf8'),
          size: sizeLabel,
          fileType,
          modifiedAt: mod,
          permissions: ext === '.sh' ? '-rwxr-xr-x' : '-rw-r--r--',
          owner: 'chapri',
        });
      }
    }
  };

  walk(HOME_ROOT, '/');
  return nodes;
}

function resolveSafeHomePath(virtualPath: string): string | null {
  const cleanRel = virtualPath.replace(/^\/+/, '');
  const resolved = path.resolve(HOME_ROOT, cleanRel);
  if (!resolved.startsWith(HOME_ROOT + path.sep) && resolved !== HOME_ROOT) {
    return null;
  }
  return resolved;
}

async function startServer() {
  ensureWorkspaceSeed();

  const app = express();
  app.use(express.json({ limit: '2mb' }));

  app.get('/api/system/telemetry', async (_req, res) => {
    const cpuPct = sampleCpuPercent();
    const totalMemGb = os.totalmem() / 1024 / 1024 / 1024;
    const freeMemGb = os.freemem() / 1024 / 1024 / 1024;
    const usedMemGb = Math.max(0.2, totalMemGb - freeMemGb);

    let osRelease = '';
    try {
      osRelease = fs.readFileSync('/etc/os-release', 'utf8');
    } catch {
      osRelease = 'PRETTY_NAME="Chapri OS 1.0 (Debian Trixie)"';
    }

    let processes: Array<{ pid: number; name: string; user: string; cpu: number; mem: string }> = [];
    try {
      const { stdout } = await execFileAsync('ps', ['-eo', 'pid,user,pcpu,rss,comm', '--no-headers']);
      processes = stdout
        .trim()
        .split('\n')
        .filter(Boolean)
        .slice(0, 12)
        .map((line) => {
          const parts = line.trim().split(/\s+/);
          const pid = Number(parts[0]) || 1;
          const user = parts[1] || 'root';
          const cpu = Number(parts[2]) || 0;
          const rssKb = Number(parts[3]) || 1024;
          const name = parts.slice(4).join(' ') || 'process';
          const mem = rssKb >= 1024 ? `${Math.round(rssKb / 1024)} MB` : `${rssKb} KB`;
          return { pid, user, cpu, mem, name };
        });
    } catch {
      processes = [
        { pid: process.pid, name: 'chapri-os-server', user: 'root', cpu: cpuPct, mem: `${Math.round(process.memoryUsage().rss / 1024 / 1024)} MB` },
      ];
    }

    res.json({
      cpuPct,
      cpuCores: os.cpus().length,
      cpuModel: os.cpus()[0]?.model || 'x86_64 Virtual Core',
      totalMemGb: totalMemGb.toFixed(1),
      usedMemGb: usedMemGb.toFixed(1),
      hostname: os.hostname(),
      kernel: os.release(),
      arch: os.arch(),
      uptimeSec: Math.floor(os.uptime()),
      loadAvg: os.loadavg().map((n) => n.toFixed(2)),
      osRelease,
      processes,
    });
  });

  app.get('/api/fs/tree', (_req, res) => {
    try {
      res.json({ nodes: collectHomeTree() });
    } catch (err) {
      res.status(500).json({ error: String(err) });
    }
  });

  app.post('/api/fs/write', (req, res) => {
    const filePath = typeof req.body?.path === 'string' ? req.body.path : '';
    const content = typeof req.body?.content === 'string' ? req.body.content : '';
    const abs = resolveSafeHomePath(filePath);
    if (!abs) {
      res.status(400).json({ error: 'Invalid path' });
      return;
    }
    fs.mkdirSync(path.dirname(abs), { recursive: true });
    fs.writeFileSync(abs, content, 'utf8');
    res.json({ ok: true, nodes: collectHomeTree() });
  });

  app.post('/api/fs/mkdir', (req, res) => {
    const dirPath = typeof req.body?.path === 'string' ? req.body.path : '';
    const abs = resolveSafeHomePath(dirPath);
    if (!abs) {
      res.status(400).json({ error: 'Invalid path' });
      return;
    }
    fs.mkdirSync(abs, { recursive: true });
    res.json({ ok: true, nodes: collectHomeTree() });
  });

  app.post('/api/fs/delete', (req, res) => {
    const targetPath = typeof req.body?.path === 'string' ? req.body.path : '';
    const protectedRoots = new Set(['/', '/Workspace', '/Documents', '/Drivers', '/System']);
    if (protectedRoots.has(targetPath)) {
      res.status(400).json({ error: 'Protected system directory' });
      return;
    }
    const abs = resolveSafeHomePath(targetPath);
    if (!abs || !fs.existsSync(abs)) {
      res.status(404).json({ error: 'Path not found' });
      return;
    }
    fs.rmSync(abs, { recursive: true, force: true });
    res.json({ ok: true, nodes: collectHomeTree() });
  });

  app.post('/api/terminal/exec', async (req, res) => {
    const raw = typeof req.body?.command === 'string' ? req.body.command.trim() : '';
    const parts = raw.split(/\s+/);
    const cmd = (parts[0] || '').toLowerCase();

    const SAFE_HOST_CMDS: Record<string, [string, string[]]> = {
      uname: ['uname', parts.includes('-a') ? ['-a'] : ['-s', '-r', '-m']],
      id: ['id', []],
      whoami: ['whoami', []],
      hostname: ['hostname', []],
      uptime: ['uptime', []],
      free: ['free', ['-h']],
      df: ['df', ['-h', '/']],
      date: ['date', []],
      lscpu: ['lscpu', []],
      ps: ['ps', ['-eo', 'pid,user,pcpu,rss,comm']],
      dpkg: ['dpkg-query', ['-W', '-f=${Package}\t${Version}\t${Architecture}\n']],
    };

    const spec = SAFE_HOST_CMDS[cmd];
    if (!spec) {
      res.status(400).json({ supported: false });
      return;
    }

    try {
      const { stdout, stderr } = await execFileAsync(spec[0], spec[1], {
        timeout: 3000,
        maxBuffer: 1024 * 1024,
      });
      const text = (stdout || stderr).trim();
      const limited =
        cmd === 'dpkg' ? text.split('\n').slice(0, 45).join('\n') + '\n... (Debian package index)' : text;
      res.json({ supported: true, output: limited });
    } catch (err) {
      res.json({ supported: true, output: String(err) });
    }
  });

  app.get('/api/distro/download', (_req, res) => {
    res.setHeader('Content-Type', 'application/gzip');
    res.setHeader('Content-Disposition', 'attachment; filename="chapri-os-debian-distro.tar.gz"');

    const includeTargets = [
      'distro',
      '.github',
      'src',
      'public',
      'server.ts',
      'package.json',
      'index.html',
      'tsconfig.json',
      'vite.config.ts',
    ].filter((item) => fs.existsSync(path.join(ROOT_DIR, item)));

    const tar = spawn('tar', ['-czf', '-', '--exclude=distro/build', ...includeTargets], {
      cwd: ROOT_DIR,
    });

    tar.stdout.pipe(res);
    tar.on('error', () => {
      if (!res.headersSent) res.status(500).end('Archive error');
    });
  });

  if (process.env.NODE_ENV !== 'production') {
    const { createServer: createViteServer } = await import('vite');
    const vite = await createViteServer({
      server: { middlewareMode: true },
      appType: 'spa',
    });
    app.use(vite.middlewares);
  } else {
    const distDir = path.join(ROOT_DIR, 'dist');
    app.use(express.static(distDir));
    app.get('*', (_req, res) => {
      res.sendFile(path.join(distDir, 'index.html'));
    });
  }

  app.listen(PORT, '0.0.0.0', () => {
    console.log(`Chapri OS workstation server running on http://0.0.0.0:${PORT}`);
  });
}

startServer();
