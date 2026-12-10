import { useEffect, useState } from 'react';
import { OS_LOCALES } from '../data/locales';
import { OsLanguage } from '../types/os';

interface LockScreenProps {
  language: OsLanguage;
  onUnlock: () => void;
}

export function LockScreen({ language, onUnlock }: LockScreenProps) {
  const [now, setNow] = useState(() => new Date());
  const t = OS_LOCALES[language];

  useEffect(() => {
    const id = setInterval(() => setNow(new Date()), 5000);
    return () => clearInterval(id);
  }, []);

  const lockTime = now.toLocaleTimeString([], { hour: '2-digit', minute: '2-digit', hour12: false });
  const lockDate = now.toLocaleDateString([], { weekday: 'long', month: 'long', day: 'numeric' });

  return (
    <div className="fixed inset-0 z-[9900] bg-[#08090a]/95 backdrop-blur-xl flex flex-col items-center justify-center text-center p-6">
      <div className="mb-8">
        <div className="text-6xl font-mono font-light tracking-tight text-zinc-100 mb-1.5 tabular-nums">
          {lockTime}
        </div>
        <div className="text-xs font-mono text-zinc-500 uppercase tracking-widest">{lockDate}</div>
      </div>

      <div className="matte-panel p-6 rounded-xl w-full max-w-xs flex flex-col items-center">
        <img
          src="/assets/aistudio/image_409be93f.png"
          alt="Chapri OS"
          referrerPolicy="no-referrer"
          className="h-24 w-auto object-contain mb-3 rounded-lg"
        />
        <div className="text-sm font-semibold text-zinc-100">chapri@debian</div>
        <div className="text-[11px] font-mono text-zinc-500 mb-5">{t.lockScreen.lockedStatus}</div>
        <button
          type="button"
          onClick={onUnlock}
          className="w-full py-2 px-4 rounded-lg bg-zinc-100 hover:bg-white text-[#08090a] font-medium text-xs transition-colors"
        >
          {t.lockScreen.unlockSession}
        </button>
      </div>
    </div>
  );
}
