import {
  Activity,
  Calculator,
  Cpu,
  FileText,
  Folder,
  Globe,
  HardDriveDownload,
  Package,
  Sliders,
  Terminal,
} from 'lucide-react';
import { AppId } from '../types/os';

interface AppIconProps {
  appId: AppId;
  size?: number;
  className?: string;
}

export function AppIcon({ appId, size = 16, className = '' }: AppIconProps) {
  switch (appId) {
    case 'files':
      return <Folder size={size} className={className} strokeWidth={1.8} />;
    case 'terminal':
      return <Terminal size={size} className={className} strokeWidth={1.8} />;
    case 'monitor':
      return <Activity size={size} className={className} strokeWidth={1.8} />;
    case 'notes':
      return <FileText size={size} className={className} strokeWidth={1.8} />;
    case 'software':
      return <Package size={size} className={className} strokeWidth={1.8} />;
    case 'drivers':
      return <Cpu size={size} className={className} strokeWidth={1.8} />;
    case 'browser':
      return <Globe size={size} className={className} strokeWidth={1.8} />;
    case 'calculator':
      return <Calculator size={size} className={className} strokeWidth={1.8} />;
    case 'installer':
      return <HardDriveDownload size={size} className={className} strokeWidth={1.8} />;
    case 'settings':
      return <Sliders size={size} className={className} strokeWidth={1.8} />;
  }
}
