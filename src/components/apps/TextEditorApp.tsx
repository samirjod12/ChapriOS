import { useState } from 'react';
import { FileText } from 'lucide-react';
import { FsNode } from '../../types/os';

interface TextEditorAppProps {
  filePath?: string;
  fs: FsNode[];
  onSaveFile: (path: string, content: string) => void;
}

const DEFAULT_BRIEF = `# Chapri OS Debian Architecture Brief

## Build & Distribution Targets
- Base: Debian GNU/Linux 13 (trixie) amd64
- Input Drivers: libinput, evdev, synaptics, psmouse, atkbd, usbhid
- VirtualBox Support: virtualbox-guest-x11, virtualbox-guest-utils, VMSVGA 3D
- CI Compilation: .github/workflows/build-chapri-iso.yml -> chapri-os-1.0-amd64.iso

## Notes
All hardware drivers and VirtualBox Guest Additions verified for desktop & VM deployment.
`;

export function TextEditorApp({ filePath, fs, onSaveFile }: TextEditorAppProps) {
  const targetPath = filePath || '/Workspace/chapri_brief.md';
  const existing = fs.find((n) => n.path === targetPath);
  const [content, setContent] = useState(existing?.content ?? DEFAULT_BRIEF);
  const [status, setStatus] = useState<'Saved' | 'Modified' | 'Committed ✓'>('Saved');

  const words = content.trim() ? content.trim().split(/\s+/).length : 0;
  const chars = content.length;
  const fileName = targetPath.split('/').pop() || 'chapri_brief.md';

  const handleCommit = () => {
    onSaveFile(targetPath, content);
    setStatus('Committed ✓');
    setTimeout(() => setStatus('Saved'), 1800);
  };

  return (
    <div className="h-full flex flex-col bg-[#08090a]">
      <div className="h-9 px-3.5 border-b border-[#262b31] flex items-center justify-between bg-[#0a0b0d] text-xs">
        <div className="flex items-center space-x-2 font-mono text-[11px] text-zinc-400">
          <FileText className="w-3.5 h-3.5 text-zinc-500" />
          <span className="text-zinc-200">{fileName}</span>
        </div>
        <div className="flex items-center space-x-3">
          <span className="text-[10px] font-mono text-zinc-500 tabular-nums">
            {words} words · {chars} chars
          </span>
          <span
            className={`text-[10px] font-mono ${
              status === 'Committed ✓' ? 'text-zinc-100' : 'text-zinc-400'
            }`}
          >
            {status}
          </span>
          <button
            type="button"
            onClick={handleCommit}
            className="px-2.5 py-1 rounded bg-[#1d2126] hover:bg-zinc-200 text-zinc-200 hover:text-[#08090a] border border-[#262b31] font-medium text-[11px] transition-colors"
          >
            Commit
          </button>
        </div>
      </div>

      <textarea
        value={content}
        onChange={(e) => {
          setContent(e.target.value);
          setStatus('Modified');
        }}
        spellCheck={false}
        className="flex-1 w-full bg-transparent p-4 font-mono text-xs text-zinc-200 leading-relaxed outline-none resize-none selectable"
      />
    </div>
  );
}
