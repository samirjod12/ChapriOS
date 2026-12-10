import { useEffect, useState } from 'react';
import { Bluetooth, Globe, Lock, Volume2, Wifi } from 'lucide-react';
import { OS_LOCALES } from '../data/locales';
import { AppId, OsLanguage } from '../types/os';

interface TopBarProps {
  activeTitle: string;
  cpuPct: number;
  ramGb: string;
  wifiOn: boolean;
  btOn: boolean;
  language: OsLanguage;
  onChangeLanguage: (lang: OsLanguage) => void;
  onToggleStartMenu: () => void;
  onToggleControlCenter: () => void;
  onOpenApp: (appId: AppId) => void;
  onLock: () => void;
}

export function TopBar({
  activeTitle,
  cpuPct,
  ramGb,
  wifiOn,
  btOn,
  language,
  onChangeLanguage,
  onToggleStartMenu,
  onToggleControlCenter,
  onOpenApp,
  onLock,
}: TopBarProps) {
  const [now, setNow] = useState(() => new Date());
  const [langOpen, setLangOpen] = useState(false);
  const t = OS_LOCALES[language];

  useEffect(() => {
    const id = setInterval(() => setNow(new Date()), 10000);
    return () => clearInterval(id);
  }, []);

  const clockTime = now.toLocaleTimeString([], { hour: '2-digit', minute: '2-digit' });
  const clockDate = now.toLocaleDateString([], { weekday: 'short', month: 'short', day: 'numeric' });

  return (
    <header
      onPointerDown={(e) => e.stopPropagation()}
      className="fixed top-0 left-0 right-0 h-[34px] bg-[#0a0b0d]/95 backdrop-blur-md border-b border-[#262b31] z-[900] px-3.5 flex items-center justify-between text-[11px] font-medium text-zinc-400"
    >
      {/* Left: Circular Chapri OS Logo Win Trigger + Brand + Active Window + Quick Nav */}
      <div className="flex items-center space-x-3 min-w-0">
        <button
          type="button"
          onClick={onToggleStartMenu}
          title="Chapri OS Launcher"
          className="flex items-center space-x-2 text-zinc-200 hover:text-white transition-colors shrink-0"
        >
          <img
            src="/assets/chapri-circle-logo.png"
            alt="Chapri OS"
            referrerPolicy="no-referrer"
            className="w-4 h-4 object-contain"
          />
          <span className="font-mono font-semibold tracking-wider text-zinc-100 whitespace-nowrap">
            CHAPRI OS <span className="text-zinc-500 font-normal">DEBIAN</span>
          </span>
        </button>

        <span className="text-[#262b31] shrink-0">|</span>
        <span className="text-zinc-200 font-medium truncate max-w-[140px] sm:max-w-xs">
          {activeTitle}
        </span>

        <nav className="hidden md:flex items-center space-x-3 text-zinc-500 pl-2">
          <button
            type="button"
            onClick={() => onOpenApp('files')}
            className="hover:text-zinc-200 transition-colors whitespace-nowrap"
          >
            {t.topbar.explorer}
          </button>
          <button
            type="button"
            onClick={() => onOpenApp('terminal')}
            className="hover:text-zinc-200 transition-colors whitespace-nowrap"
          >
            {t.topbar.terminal}
          </button>
          <button
            type="button"
            onClick={() => onOpenApp('monitor')}
            className="hover:text-zinc-200 transition-colors whitespace-nowrap"
          >
            {t.topbar.telemetry}
          </button>
          <button
            type="button"
            onClick={() => onOpenApp('notes')}
            className="hover:text-zinc-200 transition-colors whitespace-nowrap"
          >
            {t.topbar.notes}
          </button>
          <button
            type="button"
            onClick={() => onOpenApp('drivers')}
            className="hover:text-zinc-200 transition-colors whitespace-nowrap"
          >
            {t.topbar.drivers}
          </button>
        </nav>
      </div>

      {/* Right: Telemetry, Language Switcher, Quick Controls, Lock & Clock */}
      <div className="flex items-center space-x-2 shrink-0">
        <button
          type="button"
          onClick={() => onOpenApp('monitor')}
          title={t.apps.monitor}
          className="hidden sm:flex items-center space-x-2 px-2 py-0.5 rounded bg-[#14171a] hover:bg-[#1d2126] border border-[#262b31] font-mono text-[10px] text-zinc-300 transition-colors tabular-nums"
        >
          <span>
            CPU <strong className="font-semibold text-white">{cpuPct}%</strong>
          </span>
          <span className="text-[#262b31]">|</span>
          <span>
            MEM <strong className="font-semibold text-white">{ramGb}G</strong>
          </span>
        </button>

        {/* OS Language Selector */}
        <div className="relative">
          <button
            type="button"
            onClick={() => setLangOpen((prev) => !prev)}
            title="OS Language"
            className="flex items-center space-x-1 px-1.5 py-0.5 rounded hover:bg-[#1d2126] text-zinc-300 font-mono text-[10px] transition-colors"
          >
            <Globe className="w-3 h-3 text-zinc-400" />
            <span>{t.shortCode}</span>
          </button>
          {langOpen && (
            <div className="absolute right-0 top-7 w-40 matte-panel rounded-lg p-1 shadow-2xl z-[960]">
              {(Object.keys(OS_LOCALES) as OsLanguage[]).map((code) => (
                <button
                  key={code}
                  type="button"
                  onClick={() => {
                    onChangeLanguage(code);
                    setLangOpen(false);
                  }}
                  className={`flex w-full items-center justify-between rounded px-2.5 py-1.5 text-[11px] transition-colors ${
                    language === code
                      ? 'bg-[#1d2126] text-white font-medium'
                      : 'text-zinc-400 hover:bg-[#14171a] hover:text-zinc-200'
                  }`}
                >
                  <span>{OS_LOCALES[code].languageName}</span>
                  <span className="font-mono text-[10px] text-zinc-500">
                    {OS_LOCALES[code].shortCode}
                  </span>
                </button>
              ))}
            </div>
          )}
        </div>

        <button
          type="button"
          onClick={onToggleControlCenter}
          title={t.topbar.systemControls}
          className="flex items-center space-x-2 px-2 py-1 rounded hover:bg-[#1d2126] text-zinc-300 transition-colors"
        >
          <Wifi className={`w-3.5 h-3.5 ${wifiOn ? '' : 'opacity-30'}`} />
          <Bluetooth className={`w-3.5 h-3.5 ${btOn ? '' : 'opacity-30'}`} />
          <Volume2 className="w-3.5 h-3.5" />
        </button>

        <button
          type="button"
          onClick={onLock}
          title={t.topbar.lockWorkstation}
          className="p-1 rounded hover:bg-[#1d2126] text-zinc-400 hover:text-zinc-100 transition-colors"
        >
          <Lock className="w-3.5 h-3.5" />
        </button>

        <span className="text-[#262b31]">|</span>

        <div className="font-mono text-[11px] text-zinc-300 flex items-center space-x-2 tabular-nums">
          <span className="hidden md:inline text-zinc-500">{clockDate}</span>
          <span className="font-medium text-zinc-100">{clockTime}</span>
        </div>
      </div>
    </header>
  );
}
