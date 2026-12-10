import { useCallback, useEffect, useRef, useState } from 'react';
import { FileText, Folder, Layers, Sliders, Terminal } from 'lucide-react';
import { AppIcon } from './components/AppIcon';
import { ControlCenter } from './components/ControlCenter';
import { LockScreen } from './components/LockScreen';
import { StartMenu } from './components/StartMenu';
import { Taskbar } from './components/Taskbar';
import { TopBar } from './components/TopBar';
import { WindowFrame } from './components/WindowFrame';
import { BrowserApp } from './components/apps/BrowserApp';
import { CalculatorApp } from './components/apps/CalculatorApp';
import { DriversApp } from './components/apps/DriversApp';
import { FileManagerApp } from './components/apps/FileManagerApp';
import { InstallerApp } from './components/apps/InstallerApp';
import { SettingsApp } from './components/apps/SettingsApp';
import { SoftwareCenterApp } from './components/apps/SoftwareCenterApp';
import { SystemMonitorApp } from './components/apps/SystemMonitorApp';
import { TerminalApp } from './components/apps/TerminalApp';
import { TextEditorApp } from './components/apps/TextEditorApp';
import { INITIAL_FILESYSTEM } from './data/filesystem';
import { OS_LOCALES } from './data/locales';
import { INITIAL_APT_PACKAGES } from './data/packages';
import {
  AppId,
  AptPackage,
  FsNode,
  LinuxProcess,
  OsLanguage,
  ThemeToneId,
  WallpaperId,
  WindowState,
} from './types/os';

const DESKTOP_APPS: AppId[] = [
  'files',
  'terminal',
  'monitor',
  'notes',
  'software',
  'drivers',
  'browser',
  'calculator',
  'installer',
  'settings',
];

const DEFAULT_WINDOW_SPECS: Record<AppId, { width: number; height: number; x: number; y: number }> = {
  files: { width: 680, height: 430, x: 140, y: 75 },
  terminal: { width: 610, height: 410, x: 56, y: 58 },
  monitor: { width: 600, height: 440, x: 690, y: 82 },
  notes: { width: 600, height: 420, x: 210, y: 110 },
  software: { width: 620, height: 430, x: 240, y: 90 },
  drivers: { width: 660, height: 470, x: 190, y: 72 },
  browser: { width: 700, height: 470, x: 160, y: 66 },
  calculator: { width: 320, height: 410, x: 340, y: 110 },
  installer: { width: 680, height: 440, x: 200, y: 80 },
  settings: { width: 540, height: 430, x: 270, y: 95 },
};

const WALLPAPER_CLASS: Record<WallpaperId, string> = {
  'obsidian-matte': 'wallpaper-obsidian-matte',
  'carbon-grid': 'wallpaper-carbon-grid',
  'slate-gradient': 'wallpaper-slate-gradient',
};

const THEME_ORDER: ThemeToneId[] = ['obsidian', 'slate', 'gunmetal', 'titanium'];
const WALLPAPER_ORDER: WallpaperId[] = ['obsidian-matte', 'carbon-grid', 'slate-gradient'];

export default function App() {
  const [language, setLanguage] = useState<OsLanguage>(() => {
    const saved = localStorage.getItem('chapri_os_lang');
    return saved === 'hi' || saved === 'es' || saved === 'de' ? saved : 'en';
  });
  const [theme, setTheme] = useState<ThemeToneId>(() => {
    const saved = localStorage.getItem('chapri_os_tone');
    return saved === 'slate' || saved === 'gunmetal' || saved === 'titanium' ? saved : 'obsidian';
  });
  const [wallpaper, setWallpaper] = useState<WallpaperId>(() => {
    const saved = localStorage.getItem('chapri_os_wp');
    return saved === 'carbon-grid' || saved === 'slate-gradient' ? saved : 'obsidian-matte';
  });
  const [highContrast, setHighContrast] = useState<boolean>(
    () => localStorage.getItem('chapri_os_hc') === 'true'
  );

  const [wifiOn, setWifiOn] = useState(true);
  const [btOn, setBtOn] = useState(true);
  const [brightness, setBrightness] = useState(100);
  const [volume, setVolume] = useState(75);
  const [locked, setLocked] = useState(false);

  const [cpuHistory, setCpuHistory] = useState<number[]>(() => Array(28).fill(14));
  const [ramUsed, setRamUsed] = useState('1.8');
  const [totalMemGb, setTotalMemGb] = useState('16.0');
  const [cpuCores, setCpuCores] = useState(8);
  const [kernel, setKernel] = useState('6.12.6-amd64-chapri');
  const [liveProcesses, setLiveProcesses] = useState<LinuxProcess[] | undefined>(undefined);

  const [fs, setFs] = useState<FsNode[]>(INITIAL_FILESYSTEM);
  const [packages, setPackages] = useState<AptPackage[]>(INITIAL_APT_PACKAGES);
  const [startMenuOpen, setStartMenuOpen] = useState(false);
  const [controlCenterOpen, setControlCenterOpen] = useState(false);
  const [contextMenu, setContextMenu] = useState<{ x: number; y: number } | null>(null);

  const zCounter = useRef(110);
  const winSeq = useRef(3);

  const t = OS_LOCALES[language];

  const [windows, setWindows] = useState<WindowState[]>(() => {
    const isNarrow = typeof window !== 'undefined' && window.innerWidth < 768;
    const vw = typeof window !== 'undefined' ? window.innerWidth : 1440;
    const vh = typeof window !== 'undefined' ? window.innerHeight : 900;

    const termSpec = DEFAULT_WINDOW_SPECS.terminal;
    const monSpec = DEFAULT_WINDOW_SPECS.monitor;

    const initWins: WindowState[] = [
      {
        id: 'win-terminal',
        appId: 'terminal',
        title: OS_LOCALES.en.apps.terminal,
        x: Math.min(termSpec.x, Math.max(16, vw - termSpec.width - 24)),
        y: termSpec.y,
        width: Math.min(termSpec.width, vw - 32),
        height: Math.min(termSpec.height, vh - 120),
        isMinimized: false,
        isMaximized: isNarrow,
        zIndex: 101,
      },
    ];

    if (!isNarrow) {
      initWins.push({
        id: 'win-monitor',
        appId: 'monitor',
        title: OS_LOCALES.en.apps.monitor,
        x: Math.min(monSpec.x, Math.max(16, vw - monSpec.width - 24)),
        y: monSpec.y,
        width: Math.min(monSpec.width, vw - 32),
        height: Math.min(monSpec.height, vh - 120),
        isMinimized: false,
        isMaximized: false,
        zIndex: 102,
      });
    }

    return initWins;
  });

  const [activeWindowId, setActiveWindowId] = useState<string | null>(() =>
    typeof window !== 'undefined' && window.innerWidth < 768 ? 'win-terminal' : 'win-monitor'
  );

  // Sync theme, high contrast, and language
  useEffect(() => {
    if (theme === 'obsidian') {
      document.documentElement.removeAttribute('data-theme');
    } else {
      document.documentElement.setAttribute('data-theme', theme);
    }
    localStorage.setItem('chapri_os_tone', theme);
  }, [theme]);

  useEffect(() => {
    if (highContrast) {
      document.documentElement.setAttribute('data-contrast', 'high');
    } else {
      document.documentElement.removeAttribute('data-contrast');
    }
    localStorage.setItem('chapri_os_hc', String(highContrast));
  }, [highContrast]);

  useEffect(() => {
    localStorage.setItem('chapri_os_wp', wallpaper);
  }, [wallpaper]);

  useEffect(() => {
    localStorage.setItem('chapri_os_lang', language);
    setWindows((prev) =>
      prev.map((w) => ({
        ...w,
        title: OS_LOCALES[language].apps[w.appId],
      }))
    );
  }, [language]);

  // Fetch initial persistent filesystem from Express backend
  useEffect(() => {
    fetch('/api/fs/tree')
      .then((r) => (r.ok ? r.json() : null))
      .then((data) => {
        if (data?.nodes?.length) {
          setFs(data.nodes);
        }
      })
      .catch(() => {});
  }, []);

  // Poll real Linux host telemetry from Express backend
  useEffect(() => {
    const poll = () => {
      fetch('/api/system/telemetry')
        .then((r) => (r.ok ? r.json() : null))
        .then((data) => {
          if (!data) return;
          setCpuHistory((prev) => [...prev.slice(1), Number(data.cpuPct) || 12]);
          if (data.usedMemGb) setRamUsed(String(data.usedMemGb));
          if (data.totalMemGb) setTotalMemGb(String(data.totalMemGb));
          if (data.cpuCores) setCpuCores(Number(data.cpuCores));
          if (data.kernel) setKernel(String(data.kernel));
          if (Array.isArray(data.processes)) setLiveProcesses(data.processes);
        })
        .catch(() => {});
    };
    poll();
    const id = setInterval(poll, 2000);
    return () => clearInterval(id);
  }, []);

  useEffect(() => {
    const onKeyDown = (e: KeyboardEvent) => {
      if (e.key === 'Escape') {
        setStartMenuOpen(false);
        setControlCenterOpen(false);
        setContextMenu(null);
      }
    };
    window.addEventListener('keydown', onKeyDown);
    return () => window.removeEventListener('keydown', onKeyDown);
  }, []);

  const focusWindow = useCallback((id: string) => {
    zCounter.current += 1;
    const nextZ = zCounter.current;
    setWindows((prev) =>
      prev.map((w) => (w.id === id ? { ...w, isMinimized: false, zIndex: nextZ } : w))
    );
    setActiveWindowId(id);
  }, []);

  const openApp = useCallback(
    (appId: AppId, payload?: WindowState['payload']) => {
      setStartMenuOpen(false);
      setControlCenterOpen(false);
      setContextMenu(null);

      const existing = windows.find((w) => w.appId === appId);
      if (existing && !payload) {
        focusWindow(existing.id);
        return;
      }

      if (existing && payload) {
        zCounter.current += 1;
        const nextZ = zCounter.current;
        setWindows((prev) =>
          prev.map((w) =>
            w.id === existing.id ? { ...w, payload, isMinimized: false, zIndex: nextZ } : w
          )
        );
        setActiveWindowId(existing.id);
        return;
      }

      const spec = DEFAULT_WINDOW_SPECS[appId];
      const vw = typeof window !== 'undefined' ? window.innerWidth : 1440;
      const vh = typeof window !== 'undefined' ? window.innerHeight : 900;

      zCounter.current += 1;
      const id = `win-${appId}-${winSeq.current++}`;

      setWindows((prev) => [
        ...prev,
        {
          id,
          appId,
          title: t.apps[appId],
          x: Math.min(spec.x, Math.max(16, vw - spec.width - 24)),
          y: spec.y,
          width: Math.min(spec.width, vw - 32),
          height: Math.min(spec.height, vh - 120),
          isMinimized: false,
          isMaximized: vw < 640,
          zIndex: zCounter.current,
          payload,
        },
      ]);
      setActiveWindowId(id);
    },
    [windows, focusWindow, t.apps]
  );

  const handleDockWindowSelect = (win: WindowState) => {
    setStartMenuOpen(false);
    setControlCenterOpen(false);
    if (win.id === activeWindowId && !win.isMinimized) {
      setWindows((prev) => prev.map((w) => (w.id === win.id ? { ...w, isMinimized: true } : w)));
      setActiveWindowId(null);
    } else {
      focusWindow(win.id);
    }
  };

  const handleSaveFile = useCallback((path: string, content: string) => {
    const name = path.split('/').filter(Boolean).pop() || path;
    const now = new Date();
    const stamp = `${now.getFullYear()}-${String(now.getMonth() + 1).padStart(2, '0')}-${String(
      now.getDate()
    ).padStart(2, '0')} ${String(now.getHours()).padStart(2, '0')}:${String(
      now.getMinutes()
    ).padStart(2, '0')}`;

    setFs((prev) => {
      if (prev.some((n) => n.path === path)) {
        return prev.map((n) =>
          n.path === path
            ? { ...n, content, size: `${(content.length / 1024).toFixed(1)} KB`, modifiedAt: stamp }
            : n
        );
      }
      return [
        ...prev,
        {
          name,
          path,
          type: 'file',
          content,
          size: `${Math.max(1, content.length)} B`,
          fileType: 'Markdown',
          modifiedAt: stamp,
          permissions: '-rw-r--r--',
          owner: 'chapri',
        },
      ];
    });

    fetch('/api/fs/write', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ path, content }),
    })
      .then((r) => (r.ok ? r.json() : null))
      .then((data) => {
        if (data?.nodes?.length) setFs(data.nodes);
      })
      .catch(() => {});
  }, []);

  const handleCreateFolder = useCallback((path: string) => {
    const name = path.split('/').filter(Boolean).pop() || path;
    setFs((prev) =>
      prev.some((n) => n.path === path)
        ? prev
        : [
            ...prev,
            {
              name,
              path,
              type: 'dir',
              size: '4.0 KB',
              fileType: 'Directory',
              modifiedAt: new Date().toISOString().slice(0, 16).replace('T', ' '),
              permissions: 'drwxr-xr-x',
              owner: 'chapri',
            },
          ]
    );
    fetch('/api/fs/mkdir', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ path }),
    })
      .then((r) => (r.ok ? r.json() : null))
      .then((data) => {
        if (data?.nodes?.length) setFs(data.nodes);
      })
      .catch(() => {});
  }, []);

  const handleDeleteNode = useCallback((path: string) => {
    setFs((prev) => prev.filter((n) => n.path !== path && !n.path.startsWith(path + '/')));
    fetch('/api/fs/delete', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ path }),
    })
      .then((r) => (r.ok ? r.json() : null))
      .then((data) => {
        if (data?.nodes?.length) setFs(data.nodes);
      })
      .catch(() => {});
  }, []);

  const handleTogglePackage = useCallback((name: string, install: boolean) => {
    setPackages((prev) =>
      prev.map((pkg) => (pkg.name === name ? { ...pkg, installed: install } : pkg))
    );
  }, []);

  const activeWin = windows.find((w) => w.id === activeWindowId && !w.isMinimized);
  const activeTitle = activeWin ? activeWin.title : t.topbar.workstation;
  const currentCpu = cpuHistory[cpuHistory.length - 1] ?? 16;
  const darknessOpacity = ((100 - brightness) / 100) * 0.7;

  return (
    <div
      className={`${WALLPAPER_CLASS[wallpaper]} relative h-screen w-screen overflow-hidden`}
      onPointerDown={() => {
        setStartMenuOpen(false);
        setControlCenterOpen(false);
        setContextMenu(null);
      }}
      onContextMenu={(e) => {
        if ((e.target as HTMLElement).closest('.matte-window') || (e.target as HTMLElement).closest('button')) {
          return;
        }
        e.preventDefault();
        setStartMenuOpen(false);
        setControlCenterOpen(false);
        setContextMenu({
          x: Math.min(e.clientX, window.innerWidth - 200),
          y: Math.min(e.clientY, window.innerHeight - 170),
        });
      }}
    >
      {/* Display Luminance Filter */}
      <div
        className="fixed inset-0 z-[9999] bg-black pointer-events-none transition-opacity duration-150"
        style={{ opacity: darknessOpacity }}
      />

      {/* Top Status Bar */}
      <TopBar
        activeTitle={activeTitle}
        cpuPct={currentCpu}
        ramGb={ramUsed}
        wifiOn={wifiOn}
        btOn={btOn}
        language={language}
        onChangeLanguage={setLanguage}
        onToggleStartMenu={() => {
          setControlCenterOpen(false);
          setStartMenuOpen((prev) => !prev);
        }}
        onToggleControlCenter={() => {
          setStartMenuOpen(false);
          setControlCenterOpen((prev) => !prev);
        }}
        onOpenApp={(appId) => openApp(appId)}
        onLock={() => {
          setStartMenuOpen(false);
          setControlCenterOpen(false);
          setLocked(true);
        }}
      />

      {/* Desktop Workspace */}
      <main className="fixed inset-0 pt-12 pb-20 px-4 z-10 overflow-hidden">
        {/* Desktop Icons Column */}
        <div className="flex flex-col flex-wrap gap-2.5 w-fit max-h-[calc(100vh-140px)]">
          {DESKTOP_APPS.map((appId) => (
            <button
              key={appId}
              type="button"
              onDoubleClick={() => openApp(appId)}
              onClick={() => {
                if (window.innerWidth < 768) openApp(appId);
              }}
              className="group w-24 p-2 rounded-lg hover:bg-white/[0.04] focus:bg-white/[0.07] border border-transparent focus:border-[#262b31] flex flex-col items-center text-center transition-colors"
            >
              <div className="w-11 h-11 rounded-xl bg-[#14171a] border border-[#262b31] group-hover:border-zinc-500 flex items-center justify-center mb-1.5 transition-colors">
                <AppIcon
                  appId={appId}
                  size={20}
                  className="text-zinc-300 group-hover:text-white transition-colors"
                />
              </div>
              <span className="text-[11px] font-medium text-zinc-300 group-hover:text-white leading-tight">
                {t.apps[appId]}
              </span>
            </button>
          ))}
        </div>

        {/* Window Layer */}
        <div className="absolute inset-0 pointer-events-none">
          {windows.map((win) => (
            <WindowFrame
              key={win.id}
              win={win}
              isActive={win.id === activeWindowId}
              onFocus={() => focusWindow(win.id)}
              onClose={() => {
                setWindows((prev) => prev.filter((w) => w.id !== win.id));
                if (activeWindowId === win.id) setActiveWindowId(null);
              }}
              onMinimize={() => {
                setWindows((prev) =>
                  prev.map((w) => (w.id === win.id ? { ...w, isMinimized: true } : w))
                );
                if (activeWindowId === win.id) setActiveWindowId(null);
              }}
              onToggleMaximize={() => {
                setWindows((prev) =>
                  prev.map((w) => (w.id === win.id ? { ...w, isMaximized: !w.isMaximized } : w))
                );
                focusWindow(win.id);
              }}
              onMove={(x, y) => {
                setWindows((prev) => prev.map((w) => (w.id === win.id ? { ...w, x, y } : w)));
              }}
              onResize={(width, height) => {
                setWindows((prev) =>
                  prev.map((w) => (w.id === win.id ? { ...w, width, height } : w))
                );
              }}
            >
              {win.appId === 'terminal' && (
                <TerminalApp
                  fs={fs}
                  packages={packages}
                  kernel={kernel}
                  cpuCores={cpuCores}
                  totalMemGb={totalMemGb}
                  onTogglePackage={handleTogglePackage}
                  onChangeTheme={setTheme}
                  onCreateFile={(path, content = '') => handleSaveFile(path, content)}
                  onCreateFolder={handleCreateFolder}
                  onDeleteNode={handleDeleteNode}
                />
              )}
              {win.appId === 'monitor' && (
                <SystemMonitorApp
                  cpuVal={currentCpu}
                  cpuHistory={cpuHistory}
                  ramUsed={ramUsed}
                  totalMemGb={totalMemGb}
                  cpuCores={cpuCores}
                  kernel={kernel}
                  liveProcesses={liveProcesses}
                />
              )}
              {win.appId === 'files' && (
                <FileManagerApp
                  fs={fs}
                  onOpenInNotes={(filePath) => openApp('notes', { filePath })}
                  onCreateFile={(path) => handleSaveFile(path, '')}
                  onCreateFolder={handleCreateFolder}
                  onDeleteNode={handleDeleteNode}
                />
              )}
              {win.appId === 'notes' && (
                <TextEditorApp
                  filePath={win.payload?.filePath}
                  fs={fs}
                  onSaveFile={handleSaveFile}
                />
              )}
              {win.appId === 'software' && (
                <SoftwareCenterApp packages={packages} onTogglePackage={handleTogglePackage} />
              )}
              {win.appId === 'drivers' && <DriversApp language={language} />}
              {win.appId === 'browser' && <BrowserApp />}
              {win.appId === 'calculator' && <CalculatorApp />}
              {win.appId === 'installer' && <InstallerApp />}
              {win.appId === 'settings' && (
                <SettingsApp
                  language={language}
                  onChangeLanguage={setLanguage}
                  theme={theme}
                  onChangeTheme={setTheme}
                  wallpaper={wallpaper}
                  onChangeWallpaper={setWallpaper}
                  highContrast={highContrast}
                  onToggleHighContrast={() => setHighContrast((prev) => !prev)}
                />
              )}
            </WindowFrame>
          ))}
        </div>
      </main>

      {/* Application Launcher Popover */}
      <StartMenu
        isOpen={startMenuOpen}
        language={language}
        onClose={() => setStartMenuOpen(false)}
        onLaunchApp={(appId) => openApp(appId)}
        onLock={() => setLocked(true)}
      />

      {/* Quick Settings Control Center */}
      <ControlCenter
        isOpen={controlCenterOpen}
        language={language}
        wifiOn={wifiOn}
        btOn={btOn}
        brightness={brightness}
        volume={volume}
        theme={theme}
        wallpaper={wallpaper}
        onToggleWifi={() => setWifiOn((p) => !p)}
        onToggleBt={() => setBtOn((p) => !p)}
        onCycleTheme={() =>
          setTheme((prev) => THEME_ORDER[(THEME_ORDER.indexOf(prev) + 1) % THEME_ORDER.length])
        }
        onCycleWallpaper={() =>
          setWallpaper(
            (prev) => WALLPAPER_ORDER[(WALLPAPER_ORDER.indexOf(prev) + 1) % WALLPAPER_ORDER.length]
          )
        }
        onChangeBrightness={setBrightness}
        onChangeVolume={setVolume}
      />

      {/* Desktop Context Menu */}
      {contextMenu && (
        <div
          style={{ left: contextMenu.x, top: contextMenu.y }}
          onPointerDown={(e) => e.stopPropagation()}
          className="fixed w-48 matte-panel rounded-lg py-1 z-[960] shadow-2xl text-[11px]"
        >
          <button
            type="button"
            onClick={() => openApp('terminal')}
            className="w-full px-3 py-1.5 text-left hover:bg-[#1d2126] flex items-center gap-2.5 text-zinc-200"
          >
            <Terminal className="w-3.5 h-3.5 text-zinc-400" /> {t.contextMenu.openTerminal}
          </button>
          <button
            type="button"
            onClick={() => openApp('files')}
            className="w-full px-3 py-1.5 text-left hover:bg-[#1d2126] flex items-center gap-2.5 text-zinc-200"
          >
            <Folder className="w-3.5 h-3.5 text-zinc-400" /> {t.contextMenu.browseWorkspace}
          </button>
          <button
            type="button"
            onClick={() => openApp('notes')}
            className="w-full px-3 py-1.5 text-left hover:bg-[#1d2126] flex items-center gap-2.5 text-zinc-200"
          >
            <FileText className="w-3.5 h-3.5 text-zinc-400" /> {t.contextMenu.newNoteBuffer}
          </button>
          <div className="my-1 border-t border-[#262b31]" />
          <button
            type="button"
            onClick={() => {
              setWallpaper(
                (prev) =>
                  WALLPAPER_ORDER[(WALLPAPER_ORDER.indexOf(prev) + 1) % WALLPAPER_ORDER.length]
              );
              setContextMenu(null);
            }}
            className="w-full px-3 py-1.5 text-left hover:bg-[#1d2126] flex items-center gap-2.5 text-zinc-200"
          >
            <Layers className="w-3.5 h-3.5 text-zinc-400" /> {t.contextMenu.cycleBackdrop}
          </button>
          <button
            type="button"
            onClick={() => openApp('settings')}
            className="w-full px-3 py-1.5 text-left hover:bg-[#1d2126] flex items-center gap-2.5 text-zinc-200"
          >
            <Sliders className="w-3.5 h-3.5 text-zinc-400" /> {t.contextMenu.preferences}
          </button>
        </div>
      )}

      {/* Floating Minimalist Dock with Circular Chapri OS Win Button */}
      <Taskbar
        windows={windows}
        activeWindowId={activeWindowId}
        startMenuOpen={startMenuOpen}
        onToggleStartMenu={() => {
          setControlCenterOpen(false);
          setStartMenuOpen((prev) => !prev);
        }}
        onOpenOrFocusApp={(appId) => openApp(appId)}
        onSelectWindow={handleDockWindowSelect}
        language={language}
      />

      {/* Lock Screen Overlay */}
      {locked && <LockScreen language={language} onUnlock={() => setLocked(false)} />}
    </div>
  );
}
