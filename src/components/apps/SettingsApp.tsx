import { OS_LOCALES } from '../../data/locales';
import { OsLanguage, ThemeToneId, WallpaperId } from '../../types/os';

interface SettingsAppProps {
  language: OsLanguage;
  onChangeLanguage: (lang: OsLanguage) => void;
  theme: ThemeToneId;
  onChangeTheme: (theme: ThemeToneId) => void;
  wallpaper: WallpaperId;
  onChangeWallpaper: (wp: WallpaperId) => void;
  highContrast: boolean;
  onToggleHighContrast: () => void;
}

const THEMES: { id: ThemeToneId; name: string; swatch: string }[] = [
  { id: 'obsidian', name: 'Platinum Silver', swatch: '#e4e7eb' },
  { id: 'slate', name: 'Cool Slate', swatch: '#94a3b8' },
  { id: 'gunmetal', name: 'Gunmetal Steel', swatch: '#8294a6' },
  { id: 'titanium', name: 'Warm Titanium', swatch: '#d6d3d1' },
];

const WALLPAPERS: { id: WallpaperId; name: string; cls: string }[] = [
  { id: 'obsidian-matte', name: 'Obsidian Matte', cls: 'wallpaper-obsidian-matte' },
  { id: 'carbon-grid', name: 'Carbon Architectural Grid', cls: 'wallpaper-carbon-grid' },
  { id: 'slate-gradient', name: 'Brushed Slate Gradient', cls: 'wallpaper-slate-gradient' },
];

export function SettingsApp({
  language,
  onChangeLanguage,
  theme,
  onChangeTheme,
  wallpaper,
  onChangeWallpaper,
  highContrast,
  onToggleHighContrast,
}: SettingsAppProps) {
  const t = OS_LOCALES[language];

  return (
    <div className="p-5 space-y-5 text-xs overflow-y-auto h-full">
      {/* Monochrome Accent Tone */}
      <div>
        <h3 className="text-xs font-semibold uppercase tracking-wider text-zinc-200 mb-1">
          {t.settings.accentTitle}
        </h3>
        <p className="text-zinc-500 text-[11px] mb-3">{t.settings.accentSub}</p>
        <div className="grid grid-cols-2 sm:grid-cols-4 gap-2">
          {THEMES.map((item) => (
            <button
              key={item.id}
              type="button"
              onClick={() => onChangeTheme(item.id)}
              className={`p-2.5 rounded-lg border flex flex-col items-center gap-2 transition-colors ${
                theme === item.id
                  ? 'border-zinc-300 bg-[#1d2126]'
                  : 'border-[#262b31] bg-[#14171a] hover:bg-[#1d2126]'
              }`}
            >
              <span
                className="w-5 h-5 rounded-full border border-white/20"
                style={{ background: item.swatch }}
              />
              <span className="font-medium text-zinc-200 text-[11px]">{item.name}</span>
            </button>
          ))}
        </div>
      </div>

      {/* Architectural Backdrop */}
      <div className="border-t border-[#262b31] pt-4">
        <h3 className="text-xs font-semibold uppercase tracking-wider text-zinc-200 mb-1">
          {t.settings.backdropTitle}
        </h3>
        <p className="text-zinc-500 text-[11px] mb-3">{t.settings.backdropSub}</p>
        <div className="grid grid-cols-1 sm:grid-cols-3 gap-2">
          {WALLPAPERS.map((wp) => (
            <button
              key={wp.id}
              type="button"
              onClick={() => onChangeWallpaper(wp.id)}
              className={`p-2.5 rounded-lg border text-left transition-colors ${
                wallpaper === wp.id
                  ? 'border-zinc-300 bg-[#1d2126]'
                  : 'border-[#262b31] bg-[#14171a] hover:bg-[#1d2126]'
              }`}
            >
              <div className={`w-full h-9 rounded mb-2 border border-[#262b31] ${wp.cls}`} />
              <div className="font-medium text-zinc-200 text-[11px]">{wp.name}</div>
            </button>
          ))}
        </div>
      </div>

      {/* OS Shell Language */}
      <div className="border-t border-[#262b31] pt-4">
        <h3 className="text-xs font-semibold uppercase tracking-wider text-zinc-200 mb-1">
          {t.settings.languageTitle}
        </h3>
        <p className="text-zinc-500 text-[11px] mb-3">{t.settings.languageSub}</p>
        <div className="grid grid-cols-2 sm:grid-cols-4 gap-2">
          {(Object.keys(OS_LOCALES) as OsLanguage[]).map((code) => (
            <button
              key={code}
              type="button"
              onClick={() => onChangeLanguage(code)}
              className={`px-3 py-2 rounded-lg border text-left flex items-center justify-between transition-colors ${
                language === code
                  ? 'border-zinc-300 bg-[#1d2126] text-white font-medium'
                  : 'border-[#262b31] bg-[#14171a] text-zinc-300 hover:bg-[#1d2126]'
              }`}
            >
              <span className="truncate">{OS_LOCALES[code].languageName}</span>
              <span className="font-mono text-[10px] text-zinc-500">
                {OS_LOCALES[code].shortCode}
              </span>
            </button>
          ))}
        </div>
      </div>

      {/* High Contrast Surface Mode */}
      <div className="border-t border-[#262b31] pt-4 flex items-center justify-between gap-4">
        <div>
          <h3 className="text-xs font-semibold uppercase tracking-wider text-zinc-200">
            {t.settings.highContrastTitle}
          </h3>
          <p className="text-zinc-500 text-[11px] mt-0.5">{t.settings.highContrastSub}</p>
        </div>
        <button
          type="button"
          onClick={onToggleHighContrast}
          className={`px-3 py-1.5 rounded-lg border text-[11px] shrink-0 transition-colors ${
            highContrast
              ? 'bg-zinc-100 text-[#08090a] border-zinc-100 font-semibold'
              : 'bg-[#14171a] text-zinc-300 border-[#262b31]'
          }`}
        >
          {highContrast ? t.settings.enabled : t.settings.standard}
        </button>
      </div>
    </div>
  );
}
