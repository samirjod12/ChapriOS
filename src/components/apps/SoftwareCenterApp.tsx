import { useState } from 'react';
import { Check, Download, RefreshCw, Search } from 'lucide-react';
import { AptPackage } from '../../types/os';

interface SoftwareCenterAppProps {
  packages: AptPackage[];
  onTogglePackage: (name: string, install: boolean) => void;
}

export function SoftwareCenterApp({ packages, onTogglePackage }: SoftwareCenterAppProps) {
  const [query, setQuery] = useState('');
  const [category, setCategory] = useState<'all' | 'drivers' | 'vbox' | 'cli' | 'dev'>('all');
  const [busyPkg, setBusyPkg] = useState<string | null>(null);
  const [refreshing, setRefreshing] = useState(false);

  const categories: { id: 'all' | 'drivers' | 'vbox' | 'cli' | 'dev'; label: string }[] = [
    { id: 'all', label: 'All' },
    { id: 'drivers', label: 'Debian Drivers' },
    { id: 'vbox', label: 'VirtualBox' },
    { id: 'cli', label: 'CLI' },
    { id: 'dev', label: 'Build & Dev' },
  ];

  const filtered = packages.filter((pkg) => {
    const matchCat = category === 'all' || pkg.category === category;
    const matchQuery =
      pkg.name.toLowerCase().includes(query.toLowerCase()) ||
      pkg.description.toLowerCase().includes(query.toLowerCase());
    return matchCat && matchQuery;
  });

  const handleToggle = (pkg: AptPackage) => {
    setBusyPkg(pkg.name);
    setTimeout(() => {
      onTogglePackage(pkg.name, !pkg.installed);
      setBusyPkg(null);
    }, 450);
  };

  return (
    <div className="flex h-full flex-col bg-[#0e1012] text-zinc-200 text-xs">
      <div className="flex flex-wrap items-center justify-between gap-2.5 border-b border-[#262b31] bg-[#0a0b0d] px-3.5 py-2.5">
        <div className="relative flex-1 min-w-[200px]">
          <Search className="w-3.5 h-3.5 text-zinc-500 absolute left-3 top-1/2 -translate-y-1/2" />
          <input
            type="text"
            value={query}
            onChange={(e) => setQuery(e.target.value)}
            placeholder="Search Debian trixie .deb packages..."
            className="w-full bg-[#08090a] border border-[#262b31] focus:border-zinc-500 rounded-lg py-1.5 pl-8 pr-3 text-xs text-zinc-100 placeholder-zinc-600 outline-none"
          />
        </div>
        <button
          type="button"
          onClick={() => {
            setRefreshing(true);
            setTimeout(() => setRefreshing(false), 600);
          }}
          className="px-2.5 py-1.5 rounded-lg bg-[#14171a] hover:bg-[#1d2126] border border-[#262b31] font-mono text-[11px] text-zinc-300 flex items-center gap-1.5 transition-colors"
        >
          <RefreshCw className={`w-3 h-3 ${refreshing ? 'animate-spin' : ''}`} />
          <span>apt update</span>
        </button>
      </div>

      <div className="flex items-center gap-1.5 border-b border-[#262b31] px-3.5 py-2 overflow-x-auto bg-[#0a0b0d]/50">
        {categories.map((cat) => (
          <button
            key={cat.id}
            type="button"
            onClick={() => setCategory(cat.id)}
            className={`px-2.5 py-1 rounded text-[11px] font-medium whitespace-nowrap transition-colors ${
              category === cat.id
                ? 'bg-[#1d2126] text-white border border-zinc-600/50'
                : 'text-zinc-400 hover:bg-[#14171a] hover:text-zinc-200 border border-transparent'
            }`}
          >
            {cat.label}
          </button>
        ))}
      </div>

      <div className="flex-1 overflow-y-auto divide-y divide-[#262b31]/70 px-3.5">
        {filtered.map((pkg) => {
          const isBusy = busyPkg === pkg.name;
          return (
            <div key={pkg.name} className="flex items-center justify-between gap-4 py-3">
              <div className="min-w-0 space-y-0.5">
                <div className="flex items-center gap-2 text-xs">
                  <span className="font-mono font-semibold text-zinc-100">{pkg.name}</span>
                  <span className="text-zinc-600">·</span>
                  <span className="font-mono text-[10px] text-zinc-400">{pkg.version}</span>
                  <span className="text-zinc-600">·</span>
                  <span className="font-mono text-[10px] text-zinc-500 tabular-nums">
                    {pkg.sizeMb} MB
                  </span>
                </div>
                <p className="text-[11px] text-zinc-400">{pkg.description}</p>
              </div>

              <button
                type="button"
                disabled={isBusy}
                onClick={() => handleToggle(pkg)}
                className={`px-3 py-1.5 rounded-lg text-[11px] font-medium shrink-0 flex items-center gap-1.5 transition-colors ${
                  pkg.installed
                    ? 'bg-[#14171a] hover:bg-[#1d2126] text-zinc-300 border border-[#262b31]'
                    : 'bg-zinc-100 hover:bg-white text-[#08090a]'
                }`}
              >
                {isBusy ? (
                  <span>Working...</span>
                ) : pkg.installed ? (
                  <>
                    <Check className="w-3 h-3 text-zinc-200" />
                    <span>Installed</span>
                  </>
                ) : (
                  <>
                    <Download className="w-3 h-3" />
                    <span>Install</span>
                  </>
                )}
              </button>
            </div>
          );
        })}
      </div>
    </div>
  );
}
