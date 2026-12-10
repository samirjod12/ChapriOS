import { Bluetooth, Contrast, Layers, Sun, Volume2, Wifi } from 'lucide-react';
import { OS_LOCALES } from '../data/locales';
import { OsLanguage, ThemeToneId, WallpaperId } from '../types/os';

interface ControlCenterProps {
  isOpen: boolean;
  language: OsLanguage;
  wifiOn: boolean;
  btOn: boolean;
  brightness: number;
  volume: number;
  theme: ThemeToneId;
  wallpaper: WallpaperId;
  onToggleWifi: () => void;
  onToggleBt: () => void;
  onCycleTheme: () => void;
  onCycleWallpaper: () => void;
  onChangeBrightness: (val: number) => void;
  onChangeVolume: (val: number) => void;
}

const THEME_SHORT: Record<ThemeToneId, string> = {
  obsidian: 'Platinum',
  slate: 'Slate',
  gunmetal: 'Gunmetal',
  titanium: 'Titanium',
};

const WP_SHORT: Record<WallpaperId, string> = {
  'obsidian-matte': 'Obsidian',
  'carbon-grid': 'Carbon',
  'slate-gradient': 'Slate',
};

export function ControlCenter({
  isOpen,
  language,
  wifiOn,
  btOn,
  brightness,
  volume,
  theme,
  wallpaper,
  onToggleWifi,
  onToggleBt,
  onCycleTheme,
  onCycleWallpaper,
  onChangeBrightness,
  onChangeVolume,
}: ControlCenterProps) {
  if (!isOpen) return null;
  const t = OS_LOCALES[language];

  return (
    <div
      onPointerDown={(e) => e.stopPropagation()}
      className="fixed top-[42px] right-3.5 w-76 matte-panel rounded-xl p-3.5 z-[950] shadow-2xl"
    >
      <div className="flex items-center justify-between mb-3 pb-2 border-b border-[#262b31]">
        <span className="text-[10px] font-mono uppercase tracking-wider text-zinc-400">
          {t.controlCenter.title}
        </span>
        <span className="text-[10px] font-mono text-zinc-500">{t.controlCenter.kernelBadge}</span>
      </div>

      <div className="grid grid-cols-2 gap-2 mb-3.5">
        <button
          type="button"
          onClick={onToggleWifi}
          className={`flex items-center space-x-2.5 p-2.5 rounded-lg border text-left transition-colors ${
            wifiOn
              ? 'bg-[#1d2126] border-zinc-600/60'
              : 'bg-[#14171a] border-[#262b31] opacity-50'
          }`}
        >
          <Wifi className="w-4 h-4 text-zinc-100 shrink-0" />
          <div className="overflow-hidden">
            <div className="text-[11px] font-medium text-zinc-100 truncate">
              {t.controlCenter.network}
            </div>
            <div className="text-[10px] font-mono text-zinc-400 truncate">
              {wifiOn ? 'Debian_eth0' : t.controlCenter.offline}
            </div>
          </div>
        </button>

        <button
          type="button"
          onClick={onToggleBt}
          className={`flex items-center space-x-2.5 p-2.5 rounded-lg border text-left transition-colors ${
            btOn
              ? 'bg-[#1d2126] border-zinc-600/60'
              : 'bg-[#14171a] border-[#262b31] opacity-50'
          }`}
        >
          <Bluetooth className="w-4 h-4 text-zinc-100 shrink-0" />
          <div className="overflow-hidden">
            <div className="text-[11px] font-medium text-zinc-100 truncate">
              {t.controlCenter.bluetooth}
            </div>
            <div className="text-[10px] font-mono text-zinc-400 truncate">
              {btOn ? t.controlCenter.enabled : t.controlCenter.disabled}
            </div>
          </div>
        </button>

        <button
          type="button"
          onClick={onCycleTheme}
          className="flex items-center space-x-2.5 p-2.5 rounded-lg bg-[#14171a] hover:bg-[#1d2126] border border-[#262b31] text-left transition-colors"
        >
          <Contrast className="w-4 h-4 text-zinc-300 shrink-0" />
          <div className="overflow-hidden">
            <div className="text-[11px] font-medium text-zinc-200 truncate">
              {t.controlCenter.tone}
            </div>
            <div className="text-[10px] font-mono text-zinc-400 truncate">
              {THEME_SHORT[theme]}
            </div>
          </div>
        </button>

        <button
          type="button"
          onClick={onCycleWallpaper}
          className="flex items-center space-x-2.5 p-2.5 rounded-lg bg-[#14171a] hover:bg-[#1d2126] border border-[#262b31] text-left transition-colors"
        >
          <Layers className="w-4 h-4 text-zinc-300 shrink-0" />
          <div className="overflow-hidden">
            <div className="text-[11px] font-medium text-zinc-200 truncate">
              {t.controlCenter.backdrop}
            </div>
            <div className="text-[10px] font-mono text-zinc-400 truncate">
              {WP_SHORT[wallpaper]}
            </div>
          </div>
        </button>
      </div>

      <div className="space-y-3 bg-[#08090a] p-2.5 rounded-lg border border-[#262b31]">
        <div>
          <div className="flex justify-between text-[10px] text-zinc-400 mb-1">
            <span className="flex items-center gap-1.5">
              <Sun className="w-3 h-3" /> {t.controlCenter.luminance}
            </span>
            <span className="font-mono text-zinc-200 tabular-nums">{brightness}%</span>
          </div>
          <input
            type="range"
            min={35}
            max={100}
            value={brightness}
            onChange={(e) => onChangeBrightness(Number(e.target.value))}
            className="w-full accent-zinc-200 h-1 bg-[#262b31] rounded cursor-pointer"
          />
        </div>

        <div>
          <div className="flex justify-between text-[10px] text-zinc-400 mb-1">
            <span className="flex items-center gap-1.5">
              <Volume2 className="w-3 h-3" /> {t.controlCenter.outputGain}
            </span>
            <span className="font-mono text-zinc-200 tabular-nums">{volume}%</span>
          </div>
          <input
            type="range"
            min={0}
            max={100}
            value={volume}
            onChange={(e) => onChangeVolume(Number(e.target.value))}
            className="w-full accent-zinc-200 h-1 bg-[#262b31] rounded cursor-pointer"
          />
        </div>
      </div>
    </div>
  );
}
