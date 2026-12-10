import { useState } from 'react';
import { FilePlus, FileText, Folder, FolderPlus, Trash2 } from 'lucide-react';
import { FsNode } from '../../types/os';

interface FileManagerAppProps {
  fs: FsNode[];
  onOpenInNotes: (filePath: string) => void;
  onCreateFile: (path: string) => void;
  onCreateFolder: (path: string) => void;
  onDeleteNode: (path: string) => void;
}

export function FileManagerApp({
  fs,
  onOpenInNotes,
  onCreateFile,
  onCreateFolder,
  onDeleteNode,
}: FileManagerAppProps) {
  const dirs = fs.filter((n) => n.type === 'dir' && n.path !== '/');
  const [currentDir, setCurrentDir] = useState('/Workspace');
  const [selectedPath, setSelectedPath] = useState<string | null>('/Workspace/chapri_distro_spec.md');
  const [creating, setCreating] = useState<'file' | 'dir' | null>(null);
  const [newName, setNewName] = useState('');

  const items = fs.filter((n) => {
    if (n.path === currentDir) return false;
    const parent = n.path.slice(0, n.path.lastIndexOf('/')) || '/';
    return parent === currentDir;
  });

  const selectedNode = fs.find((n) => n.path === selectedPath) || items[0] || null;

  const submitCreate = () => {
    const clean = newName.trim().replace(/\//g, '');
    if (clean && creating) {
      const targetPath = `${currentDir === '/' ? '' : currentDir}/${clean}`;
      if (creating === 'dir') onCreateFolder(targetPath);
      else onCreateFile(targetPath);
      setSelectedPath(targetPath);
    }
    setCreating(null);
    setNewName('');
  };

  return (
    <div className="h-full flex flex-col sm:flex-row text-xs">
      {/* Directory Sidebar */}
      <div className="w-full sm:w-44 bg-[#0a0b0d] border-b sm:border-b-0 sm:border-r border-[#262b31] p-2 flex sm:flex-col gap-1 overflow-x-auto shrink-0">
        {dirs.map((dir) => (
          <button
            key={dir.path}
            type="button"
            onClick={() => {
              setCurrentDir(dir.path);
              const firstFile = fs.find(
                (f) => f.path !== dir.path && (f.path.slice(0, f.path.lastIndexOf('/')) || '/') === dir.path
              );
              setSelectedPath(firstFile?.path || null);
            }}
            className={`px-2.5 py-1.5 rounded text-left flex items-center gap-2 transition-colors whitespace-nowrap ${
              currentDir === dir.path
                ? 'bg-[#1d2126] text-white font-medium'
                : 'text-zinc-400 hover:bg-[#14171a] hover:text-zinc-200'
            }`}
          >
            <Folder className="w-3.5 h-3.5 text-zinc-400 shrink-0" />
            <span className="truncate">{dir.name}</span>
          </button>
        ))}
      </div>

      {/* File Table & Live Preview Split */}
      <div className="flex-1 flex flex-col overflow-hidden">
        <div className="h-9 px-3 border-b border-[#262b31] flex items-center justify-between bg-[#0e1012] font-mono text-[11px] gap-2">
          <span className="text-zinc-400 truncate">
            /chapri-os<strong className="text-zinc-100 font-medium">{currentDir}</strong>
          </span>
          <div className="flex items-center gap-1.5 shrink-0">
            <button
              type="button"
              onClick={() => {
                setCreating('dir');
                setNewName('');
              }}
              className="px-2 py-1 rounded bg-[#14171a] hover:bg-[#1d2126] border border-[#262b31] text-zinc-300 flex items-center gap-1 text-[10px]"
            >
              <FolderPlus className="w-3 h-3" /> Folder
            </button>
            <button
              type="button"
              onClick={() => {
                setCreating('file');
                setNewName('');
              }}
              className="px-2 py-1 rounded bg-[#14171a] hover:bg-[#1d2126] border border-[#262b31] text-zinc-300 flex items-center gap-1 text-[10px]"
            >
              <FilePlus className="w-3 h-3" /> File
            </button>
          </div>
        </div>

        {creating && (
          <div className="flex items-center gap-2 border-b border-[#262b31] bg-[#14171a] px-3 py-1.5">
            <input
              type="text"
              autoFocus
              value={newName}
              onChange={(e) => setNewName(e.target.value)}
              onKeyDown={(e) => {
                if (e.key === 'Enter') submitCreate();
                if (e.key === 'Escape') setCreating(null);
              }}
              placeholder={creating === 'dir' ? 'new-folder' : 'notes.md'}
              className="flex-1 rounded border border-[#262b31] bg-[#08090a] px-2.5 py-1 font-mono text-[11px] text-white focus:outline-none"
            />
            <button
              type="button"
              onClick={submitCreate}
              className="px-2.5 py-1 rounded bg-zinc-100 text-[#08090a] font-medium text-[11px]"
            >
              Create
            </button>
          </div>
        )}

        <div className="flex-1 flex flex-col md:flex-row overflow-hidden">
          <div className="flex-1 overflow-y-auto">
            <table className="w-full text-left border-collapse">
              <thead>
                <tr className="border-b border-[#262b31] text-[10px] font-mono uppercase text-zinc-500 bg-[#0a0b0d]">
                  <th className="py-2 px-3 font-medium">Name</th>
                  <th className="py-2 px-2 font-medium hidden sm:table-cell">Type</th>
                  <th className="py-2 px-3 font-medium text-right">Size</th>
                  <th className="py-2 px-2 w-8" />
                </tr>
              </thead>
              <tbody className="divide-y divide-[#262b31]/60 text-[11px]">
                {items.map((item) => {
                  const isSel = selectedNode?.path === item.path;
                  return (
                    <tr
                      key={item.path}
                      onClick={() => setSelectedPath(item.path)}
                      onDoubleClick={() => {
                        if (item.type === 'dir') setCurrentDir(item.path);
                        else onOpenInNotes(item.path);
                      }}
                      className={`cursor-pointer transition-colors ${
                        isSel ? 'bg-[#1d2126] text-white' : 'hover:bg-[#14171a] text-zinc-300'
                      }`}
                    >
                      <td className="py-2 px-3 flex items-center gap-2 font-medium">
                        {item.type === 'dir' ? (
                          <Folder className="w-3.5 h-3.5 text-zinc-300 shrink-0" />
                        ) : (
                          <FileText className="w-3.5 h-3.5 text-zinc-400 shrink-0" />
                        )}
                        <span className="truncate">{item.name}</span>
                      </td>
                      <td className="py-2 px-2 text-zinc-500 font-mono text-[10px] hidden sm:table-cell">
                        {item.fileType}
                      </td>
                      <td className="py-2 px-3 text-right font-mono text-[10px] text-zinc-400 tabular-nums">
                        {item.size}
                      </td>
                      <td className="py-2 px-2 text-right">
                        <button
                          type="button"
                          onClick={(e) => {
                            e.stopPropagation();
                            onDeleteNode(item.path);
                          }}
                          title="Delete"
                          className="p-1 rounded hover:bg-[#08090a] text-zinc-500 hover:text-zinc-200"
                        >
                          <Trash2 className="w-3 h-3" />
                        </button>
                      </td>
                    </tr>
                  );
                })}
              </tbody>
            </table>
          </div>

          <div className="w-full md:w-64 border-t md:border-t-0 md:border-l border-[#262b31] bg-[#08090a] p-3 flex flex-col overflow-y-auto">
            {selectedNode ? (
              <div className="space-y-2.5">
                <div className="pb-2 border-b border-[#262b31]">
                  <div className="font-semibold text-zinc-100 text-xs truncate">
                    {selectedNode.name}
                  </div>
                  <div className="text-[10px] font-mono text-zinc-500 mt-0.5">
                    {selectedNode.fileType} · {selectedNode.size}
                  </div>
                  <div className="text-[10px] font-mono text-zinc-500">
                    Modified: {selectedNode.modifiedAt}
                  </div>
                </div>
                {selectedNode.type === 'file' ? (
                  <>
                    <pre className="p-2 rounded bg-[#0e1012] border border-[#262b31] font-mono text-[10px] text-zinc-300 whitespace-pre-wrap break-words max-h-56 overflow-y-auto selectable">
                      {selectedNode.content}
                    </pre>
                    <button
                      type="button"
                      onClick={() => onOpenInNotes(selectedNode.path)}
                      className="w-full py-1.5 px-2.5 rounded bg-[#14171a] hover:bg-[#1d2126] border border-[#262b31] text-[11px] font-medium text-zinc-200 transition-colors"
                    >
                      Open in Workspace Notes
                    </button>
                  </>
                ) : (
                  <button
                    type="button"
                    onClick={() => setCurrentDir(selectedNode.path)}
                    className="w-full py-1.5 px-2.5 rounded bg-[#14171a] hover:bg-[#1d2126] border border-[#262b31] text-[11px] font-medium text-zinc-200 transition-colors"
                  >
                    Open Folder
                  </button>
                )}
              </div>
            ) : (
              <div className="text-xs text-zinc-500 m-auto">Directory empty</div>
            )}
          </div>
        </div>
      </div>
    </div>
  );
}
