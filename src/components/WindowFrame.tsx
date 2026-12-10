import React, { useEffect, useRef, useState } from 'react';
import { Minus, Square, X } from 'lucide-react';
import { WindowState } from '../types/os';
import { AppIcon } from './AppIcon';

interface WindowFrameProps {
  win: WindowState;
  isActive: boolean;
  onFocus: () => void;
  onClose: () => void;
  onMinimize: () => void;
  onToggleMaximize: () => void;
  onMove: (x: number, y: number) => void;
  onResize: (width: number, height: number) => void;
  children: React.ReactNode;
}

export function WindowFrame({
  win,
  isActive,
  onFocus,
  onClose,
  onMinimize,
  onToggleMaximize,
  onMove,
  onResize,
  children,
}: WindowFrameProps) {
  const dragOffset = useRef<{ dx: number; dy: number } | null>(null);
  const resizeStart = useRef<{ x: number; y: number; w: number; h: number } | null>(null);
  const [interacting, setInteracting] = useState(false);

  useEffect(() => {
    const handlePointerMove = (e: PointerEvent) => {
      if (dragOffset.current) {
        const nextX = Math.max(-win.width + 100, Math.min(window.innerWidth - 100, e.clientX - dragOffset.current.dx));
        const nextY = Math.max(34, Math.min(window.innerHeight - 90, e.clientY - dragOffset.current.dy));
        onMove(nextX, nextY);
      } else if (resizeStart.current) {
        const nextW = Math.max(360, resizeStart.current.w + (e.clientX - resizeStart.current.x));
        const nextH = Math.max(260, resizeStart.current.h + (e.clientY - resizeStart.current.y));
        onResize(nextW, nextH);
      }
    };

    const handlePointerUp = () => {
      if (dragOffset.current || resizeStart.current) {
        dragOffset.current = null;
        resizeStart.current = null;
        setInteracting(false);
      }
    };

    window.addEventListener('pointermove', handlePointerMove);
    window.addEventListener('pointerup', handlePointerUp);
    return () => {
      window.removeEventListener('pointermove', handlePointerMove);
      window.removeEventListener('pointerup', handlePointerUp);
    };
  }, [onMove, onResize, win.width]);

  if (win.isMinimized) return null;

  const frameStyle: React.CSSProperties = win.isMaximized
    ? {
        top: 34,
        left: 0,
        width: '100vw',
        height: 'calc(100vh - 96px)',
        zIndex: win.zIndex,
      }
    : {
        left: win.x,
        top: win.y,
        width: win.width,
        height: win.height,
        zIndex: win.zIndex,
      };

  return (
    <div
      style={frameStyle}
      onPointerDown={onFocus}
      className={`matte-window absolute flex flex-col overflow-hidden pointer-events-auto ${
        win.isMaximized ? 'rounded-none border-x-0' : 'rounded-xl'
      } ${isActive ? 'active-window' : ''} ${interacting ? 'select-none' : ''}`}
    >
      {/* Monochrome Titlebar matching HTML */}
      <div
        onDoubleClick={onToggleMaximize}
        onPointerDown={(e) => {
          if (win.isMaximized) return;
          if ((e.target as HTMLElement).closest('button')) return;
          dragOffset.current = { dx: e.clientX - win.x, dy: e.clientY - win.y };
          setInteracting(true);
        }}
        className="h-9 px-3.5 bg-[#0a0b0d] border-b border-[#262b31] flex items-center justify-between cursor-grab active:cursor-grabbing shrink-0"
      >
        <div className="flex items-center space-x-2 min-w-0">
          <AppIcon appId={win.appId} size={14} className="text-zinc-400 shrink-0" />
          <span className="text-xs font-medium tracking-tight text-zinc-200 truncate">
            {win.title}
          </span>
        </div>

        <div className="flex items-center space-x-1 shrink-0">
          <button
            type="button"
            onClick={onMinimize}
            title="Minimize"
            className="w-6 h-6 rounded hover:bg-[#1d2126] flex items-center justify-center text-zinc-400 hover:text-zinc-100 transition-colors"
          >
            <Minus size={14} />
          </button>
          <button
            type="button"
            onClick={onToggleMaximize}
            title="Maximize / Restore"
            className="w-6 h-6 rounded hover:bg-[#1d2126] flex items-center justify-center text-zinc-400 hover:text-zinc-100 transition-colors"
          >
            <Square size={12} />
          </button>
          <button
            type="button"
            onClick={onClose}
            title="Close"
            className="w-6 h-6 rounded hover:bg-zinc-200 flex items-center justify-center text-zinc-400 hover:text-[#08090a] transition-colors"
          >
            <X size={14} />
          </button>
        </div>
      </div>

      {/* Window Body */}
      <div className="flex-1 overflow-auto relative bg-[#0e1012] text-zinc-200 selectable">
        {children}
      </div>

      {!win.isMaximized && (
        <div
          onPointerDown={(e) => {
            e.stopPropagation();
            resizeStart.current = { x: e.clientX, y: e.clientY, w: win.width, h: win.height };
            setInteracting(true);
          }}
          className="absolute bottom-0 right-0 h-3.5 w-3.5 cursor-nwse-resize"
          title="Resize"
        />
      )}
    </div>
  );
}
