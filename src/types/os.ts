export type AppId =
  | 'files'
  | 'terminal'
  | 'monitor'
  | 'notes'
  | 'software'
  | 'drivers'
  | 'browser'
  | 'calculator'
  | 'installer'
  | 'settings';

export type OsLanguage = 'en' | 'hi' | 'es' | 'de';

export type WallpaperId = 'obsidian-matte' | 'carbon-grid' | 'slate-gradient';

export type ThemeToneId = 'obsidian' | 'slate' | 'gunmetal' | 'titanium';

export interface WindowState {
  id: string;
  appId: AppId;
  title: string;
  x: number;
  y: number;
  width: number;
  height: number;
  isMinimized: boolean;
  isMaximized: boolean;
  zIndex: number;
  payload?: {
    filePath?: string;
    initialDir?: string;
  };
}

export interface FsNode {
  name: string;
  path: string;
  type: 'dir' | 'file';
  content?: string;
  size: string;
  fileType: string;
  modifiedAt: string;
  permissions: string;
  owner: string;
}

export interface AptPackage {
  name: string;
  version: string;
  category: 'drivers' | 'vbox' | 'cli' | 'dev';
  description: string;
  sizeMb: number;
  installed: boolean;
  dependencies: string[];
}

export interface LinuxProcess {
  pid: number;
  name: string;
  user: string;
  cpu: number;
  mem: string;
}

export interface DebianDriver {
  module: string;
  category: 'input' | 'virtualbox' | 'display' | 'storage' | 'network';
  device: string;
  driver: string;
  package: string;
  status: 'loaded' | 'active';
}
