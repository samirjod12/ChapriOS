import { useEffect, useState } from 'react';
import { ArrowUpDown } from 'lucide-react';
import { INITIAL_PROCESSES } from '../../data/packages';
import { LinuxProcess } from '../../types/os';

interface SystemMonitorAppProps {
  cpuVal: number;
  cpuHistory: number[];
  ramUsed: string;
  totalMemGb: string;
  cpuCores: number;
  kernel: string;
  liveProcesses?: LinuxProcess[];
}

export function SystemMonitorApp({
  cpuVal,
  cpuHistory,
  ramUsed,
  totalMemGb,
  cpuCores,
  kernel,
  liveProcesses,
}: SystemMonitorAppProps) {
  const [processes, setProcesses] = useState<LinuxProcess[]>(
    liveProcesses && liveProcesses.length > 0 ? liveProcesses : INITIAL_PROCESSES
  );
  const [sortAsc, setSortAsc] = useState(false);

  useEffect(() => {
    if (liveProcesses && liveProcesses.length > 0) {
      setProcesses(liveProcesses);
    }
  }, [liveProcesses]);

  const totalMem = Math.max(1, parseFloat(totalMemGb) || 32);
  const ramPct = Math.min(100, Math.round((parseFloat(ramUsed) / totalMem) * 100));
  const width = 400;
  const height = 72;
  const step = width / Math.max(1, cpuHistory.length - 1);
  const points = cpuHistory
    .map((val, idx) => `${(idx * step).toFixed(1)},${(height - (val / 100) * height).toFixed(1)}`)
    .join(' ');
  const areaPoints = `0,${height} ${points} ${width},${height}`;

  const handleSort = () => {
    const next = !sortAsc;
    setSortAsc(next);
    setProcesses((prev) => [...prev].sort((a, b) => (next ? a.cpu - b.cpu : b.cpu - a.cpu)));
  };

  return (
    <div className="p-4 space-y-3.5 text-xs">
      {/* CPU Line Chart Panel */}
      <div className="p-3.5 rounded-lg bg-[#14171a] border border-[#262b31]">
        <div className="flex justify-between items-center mb-2">
          <span className="font-mono uppercase text-[10px] tracking-wider text-zinc-400">
            Processor Utilization ({cpuCores}-Core x86_64)
          </span>
          <span className="font-mono font-semibold text-white tabular-nums">{cpuVal}%</span>
        </div>
        <svg viewBox="0 0 400 72" className="w-full h-16 overflow-visible">
          <defs>
            <linearGradient id="monoGrad" x1="0" y1="0" x2="0" y2="1">
              <stop offset="0%" stopColor="#e4e7eb" stopOpacity="0.16" />
              <stop offset="100%" stopColor="#e4e7eb" stopOpacity="0.0" />
            </linearGradient>
          </defs>
          <line x1="0" y1="18" x2="400" y2="18" stroke="#262b31" strokeDasharray="3 3" strokeWidth="1" />
          <line x1="0" y1="36" x2="400" y2="36" stroke="#262b31" strokeDasharray="3 3" strokeWidth="1" />
          <line x1="0" y1="54" x2="400" y2="54" stroke="#262b31" strokeDasharray="3 3" strokeWidth="1" />
          <polygon points={areaPoints} fill="url(#monoGrad)" />
          <polyline
            fill="none"
            stroke="var(--accent-primary)"
            strokeWidth="1.5"
            strokeLinejoin="round"
            points={points}
          />
        </svg>
      </div>

      {/* Memory, Storage & Telemetry Grid */}
      <div className="grid grid-cols-1 sm:grid-cols-2 gap-3">
        <div className="p-3 rounded-lg bg-[#14171a] border border-[#262b31] space-y-2.5">
          <div>
            <div className="flex justify-between text-[11px] mb-1">
              <span className="text-zinc-400">System Memory</span>
              <span className="font-mono text-zinc-200 tabular-nums">
                {ramUsed} / {totalMemGb} GB ({ramPct}%)
              </span>
            </div>
            <div className="w-full h-1.5 bg-[#08090a] rounded overflow-hidden">
              <div
                className="h-full bg-zinc-200 transition-all duration-500"
                style={{ width: `${ramPct}%` }}
              />
            </div>
          </div>
          <div>
            <div className="flex justify-between text-[11px] mb-1">
              <span className="text-zinc-400">Kernel Release</span>
              <span className="font-mono text-zinc-200 truncate max-w-[160px]">{kernel}</span>
            </div>
            <div className="w-full h-1.5 bg-[#08090a] rounded overflow-hidden">
              <div className="h-full bg-zinc-400" style={{ width: '24%' }} />
            </div>
          </div>
        </div>

        <div className="p-3 rounded-lg bg-[#14171a] border border-[#262b31] flex flex-col justify-between font-mono text-[11px]">
          <div className="flex justify-between items-center pb-1.5 border-b border-[#262b31]">
            <span className="text-zinc-500">VBOX / INPUT SUBSYSTEM</span>
            <span className="text-zinc-100">libinput + VBoxClient</span>
          </div>
          <div className="flex justify-between items-center pt-1.5">
            <span className="text-zinc-500">DISTRO BASE</span>
            <span className="text-zinc-200">Debian 13 (trixie)</span>
          </div>
        </div>
      </div>

      {/* Interactive Process List */}
      <div className="rounded-lg bg-[#14171a] border border-[#262b31] overflow-hidden">
        <div className="px-3 py-2 bg-[#0a0b0d] border-b border-[#262b31] flex items-center justify-between">
          <span className="font-mono text-[10px] uppercase tracking-wider text-zinc-400">
            Active Linux Processes
          </span>
          <button
            type="button"
            onClick={handleSort}
            className="text-[10px] font-mono text-zinc-300 hover:text-white flex items-center gap-1"
          >
            Sort CPU <ArrowUpDown className="w-3 h-3" />
          </button>
        </div>
        <div className="divide-y divide-[#262b31] font-mono text-[11px]">
          {processes.map((proc) => (
            <div
              key={proc.pid}
              className="px-3 py-2 flex items-center justify-between hover:bg-[#1d2126]/60 transition-colors"
            >
              <div className="flex items-center space-x-3 min-w-0">
                <span className="text-zinc-500 w-10 tabular-nums">{proc.pid}</span>
                <span className="text-zinc-200 truncate">{proc.name}</span>
              </div>
              <div className="flex items-center space-x-4 shrink-0">
                <span className="text-zinc-300 w-12 text-right tabular-nums">
                  {proc.cpu.toFixed(1)}%
                </span>
                <span className="text-zinc-400 w-16 text-right hidden sm:inline tabular-nums">
                  {proc.mem}
                </span>
                <button
                  type="button"
                  onClick={() => setProcesses((prev) => prev.filter((p) => p.pid !== proc.pid))}
                  className="px-2 py-0.5 rounded bg-[#08090a] hover:bg-zinc-200 text-zinc-400 hover:text-[#08090a] border border-[#262b31] text-[10px] transition-colors"
                >
                  End
                </button>
              </div>
            </div>
          ))}
        </div>
      </div>
    </div>
  );
}
