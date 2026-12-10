import { useState } from 'react';
import { Power, Search, Sliders } from 'lucide-react';
import { OS_LOCALES } from '../data/locales';
import { AppId, OsLanguage } from '../types/os';
import { AppIcon } from './AppIcon';

interface StartMenuProps {
  isOpen: boolean;
  language: OsLanguage;
  onClose: () => void;
  onLaunchApp: (appId: AppId) => void;
  onLock: () => void;
}

const SUITE_APPS: AppId[] = [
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

export function StartMenu({
  isOpen,
  language,
  onClose,
  onLaunchApp,
  onLock,
}: StartMenuProps) {
  const [query, setQuery] = useState('');
  const t = OS_LOCALES[language];

  if (!isOpen) return null;

  const filtered = SUITE_APPS.filter(
    (id) =>
      t.apps[id].toLowerCase().includes(query.trim().toLowerCase()) ||
      id.toLowerCase().includes(query.trim().toLowerCase())
  );

  return (
    <div
      onPointerDown={(e) => e.stopPropagation()}
      className="fixed bottom-[70px] left-1/2 -translate-x-1/2 w-[92vw] max-w-[480px] matte-panel rounded-xl p-4 z-[950] shadow-2xl"
    >
      <div className="relative mb-3.5">
        <Search className="w-3.5 h-3.5 text-zinc-500 absolute left-3 top-1/2 -translate-y-1/2" />
        <input
          type="text"
          autoFocus
          value={query}
          onChange={(e) => setQuery(e.target.value)}
          placeholder={t.launcher.searchPlaceholder}
          className="w-full bg-[#08090a] border border-[#262b31] focus:border-zinc-500 rounded-lg py-2 pl-9 pr-3 text-xs text-zinc-100 placeholder-zinc-600 outline-none transition-colors"
        />
      </div>

      <div className="text-[10px] font-mono uppercase tracking-wider text-zinc-500 mb-2 px-1">
        {t.launcher.suiteTitle}
      </div>

      {filtered.length === 0 ? (
        <div className="py-6 text-center text-xs text-zinc-500">{t.launcher.noResults}</div>
      ) : (
        <div className="grid grid-cols-3 sm:grid-cols-4 gap-2 mb-3.5">
          {filtered.map((appId) => (
            <button
              key={appId}
              type="button"
              onClick={() => {
                onLaunchApp(appId);
                onClose();
                setQuery('');
              }}
              className="flex flex-col items-center p-2.5 rounded-lg hover:bg-[#1d2126] border border-transparent hover:border-[#262b31] transition-colors group"
            >
              <div className="w-10 h-10 rounded-lg bg-[#14171a] border border-[#262b31] flex items-center justify-center mb-1.5">
                <AppIcon appId={appId} size={16} className="text-zinc-300 group-hover:text-white" />
              </div>
              <span className="text-[11px] font-medium text-zinc-300 text-center leading-tight">
                {t.apps[appId]}
              </span>
            </button>
          ))}
        </div>
      )}

      <div className="pt-3 border-t border-[#262b31] flex items-center justify-between text-[11px] text-zinc-400">
        <div className="flex items-center space-x-2.5">
          <div className="w-6 h-6 rounded bg-[#1d2126] border border-[#262b31] flex items-center justify-center overflow-hidden p-0.5">
            <img
              src="/assets/chapri-circle-logo.png"
              alt="Chapri OS"
              referrerPolicy="no-referrer"
              className="w-full h-full object-contain"
            />
          </div>
          <div>
            <div className="text-zinc-200 font-medium leading-none">chapri</div>
            <div className="text-[10px] font-mono text-zinc-500 mt-0.5">
              {t.launcher.verifiedTag}
            </div>
          </div>
        </div>

        <div className="flex items-center space-x-1">
          <button
            type="button"
            onClick={() => {
              onLaunchApp('settings');
              onClose();
            }}
            className="px-2.5 py-1.5 rounded hover:bg-[#1d2126] text-zinc-300 text-[11px] flex items-center gap-1.5 transition-colors"
          >
            <Sliders className="w-3.5 h-3.5" /> {t.launcher.preferences}
          </button>
          <button
            type="button"
            onClick={() => {
              onClose();
              onLock();
            }}
            className="px-2.5 py-1.5 rounded hover:bg-[#1d2126] text-zinc-300 text-[11px] flex items-center gap-1.5 transition-colors"
          >
            <Power className="w-3.5 h-3.5" /> {t.launcher.lock}
          </button>
        </div>
      </div>
    </div>
  );
}
