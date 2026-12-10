import { OS_LOCALES } from '../data/locales';
import { AppId, OsLanguage, WindowState } from '../types/os';
import { AppIcon } from './AppIcon';

interface TaskbarProps {
  windows: WindowState[];
  activeWindowId: string | null;
  startMenuOpen: boolean;
  onToggleStartMenu: () => void;
  onOpenOrFocusApp: (appId: AppId) => void;
  onSelectWindow: (win: WindowState) => void;
  language: OsLanguage;
}

const DOCK_APPS: AppId[] = ['files', 'terminal', 'monitor', 'notes', 'software', 'drivers', 'browser', 'settings'];

export function Taskbar({
  windows,
  activeWindowId,
  startMenuOpen,
  onToggleStartMenu,
  onOpenOrFocusApp,
  onSelectWindow,
  language,
}: TaskbarProps) {
  const t = OS_LOCALES[language];
  const openExtra = windows
    .map((w) => w.appId)
    .filter((id, i, arr) => !DOCK_APPS.includes(id) && arr.indexOf(id) === i);
  const visibleApps = [...DOCK_APPS, ...openExtra];

  return (
    <footer
      onPointerDown={(e) => e.stopPropagation()}
      className="fixed bottom-2.5 left-1/2 -translate-x-1/2 z-[900] max-w-[96vw]"
    >
      <div className="matte-panel rounded-xl px-2 py-1.5 flex items-center space-x-1.5 shadow-[0_14px_36px_rgba(0,0,0,0.88)]">
        {/* Win / Launcher Button using ONLY the Circular Chapri OS Logo with transparent bg */}
        <button
          type="button"
          onClick={onToggleStartMenu}
          title="Chapri OS Launcher (Super)"
          aria-label="Chapri OS Win Launcher"
          className={`dock-item w-10 h-10 rounded-lg flex items-center justify-center border transition-colors ${
            startMenuOpen
              ? 'bg-[#1d2126] border-zinc-400'
              : 'bg-[#14171a] hover:bg-[#1d2126] border-[#262b31]'
          }`}
        >
          <img
            src="/assets/chapri-circle-logo.png"
            alt="Chapri OS"
            referrerPolicy="no-referrer"
            className="w-6 h-6 object-contain drop-shadow-[0_1px_4px_rgba(255,255,255,0.2)]"
          />
        </button>

        <div className="h-6 w-[1px] bg-[#262b31] mx-0.5" />

        {/* Dock App Buttons */}
        <div className="flex items-center space-x-1.5">
          {visibleApps.map((appId) => {
            const matching = windows.filter((w) => w.appId === appId);
            const isOpen = matching.length > 0;
            const isActive = matching.some((w) => w.id === activeWindowId && !w.isMinimized);

            return (
              <button
                key={appId}
                type="button"
                onClick={() => {
                  if (matching.length > 0) {
                    onSelectWindow(matching[matching.length - 1]);
                  } else {
                    onOpenOrFocusApp(appId);
                  }
                }}
                title={t.apps[appId]}
                className={`dock-item relative w-10 h-10 rounded-lg border flex items-center justify-center transition-colors ${
                  isActive
                    ? 'bg-[#1d2126] border-zinc-500 text-white'
                    : 'bg-[#14171a] hover:bg-[#1d2126] border-[#262b31] text-zinc-400 hover:text-zinc-200'
                }`}
              >
                <AppIcon appId={appId} size={16} />
                {isOpen && (
                  <span
                    className={`absolute -bottom-1 h-1 rounded-full transition-all ${
                      isActive ? 'w-3 bg-[var(--accent-primary)]' : 'w-1 bg-zinc-500'
                    }`}
                  />
                )}
              </button>
            );
          })}
        </div>
      </div>
    </footer>
  );
}
