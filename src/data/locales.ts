import { OsLanguage } from '../types/os';

export interface OsStrings {
  languageName: string;
  shortCode: string;
  apps: {
    files: string;
    terminal: string;
    monitor: string;
    notes: string;
    software: string;
    drivers: string;
    browser: string;
    calculator: string;
    installer: string;
    settings: string;
  };
  topbar: {
    workstation: string;
    explorer: string;
    terminal: string;
    telemetry: string;
    notes: string;
    drivers: string;
    lockWorkstation: string;
    systemControls: string;
  };
  launcher: {
    searchPlaceholder: string;
    suiteTitle: string;
    verifiedTag: string;
    preferences: string;
    lock: string;
    noResults: string;
  };
  controlCenter: {
    title: string;
    kernelBadge: string;
    network: string;
    bluetooth: string;
    tone: string;
    backdrop: string;
    luminance: string;
    outputGain: string;
    enabled: string;
    disabled: string;
    offline: string;
  };
  contextMenu: {
    openTerminal: string;
    browseWorkspace: string;
    newNoteBuffer: string;
    cycleBackdrop: string;
    preferences: string;
  };
  lockScreen: {
    lockedStatus: string;
    unlockSession: string;
  };
  drivers: {
    title: string;
    subtitle: string;
    inputTestTitle: string;
    inputTestHint: string;
    githubTitle: string;
    vboxTitle: string;
    loaded: string;
    all: string;
    input: string;
    virtualbox: string;
    display: string;
    storage: string;
    network: string;
  };
  settings: {
    accentTitle: string;
    accentSub: string;
    backdropTitle: string;
    backdropSub: string;
    highContrastTitle: string;
    highContrastSub: string;
    languageTitle: string;
    languageSub: string;
    enabled: string;
    standard: string;
  };
}

export const OS_LOCALES: Record<OsLanguage, OsStrings> = {
  en: {
    languageName: 'English (US)',
    shortCode: 'EN',
    apps: {
      files: 'File Explorer',
      terminal: 'Terminal',
      monitor: 'System Monitor',
      notes: 'Workspace Notes',
      software: 'APT Packages',
      drivers: 'Drivers & VBox',
      browser: 'Chapri Browser',
      calculator: 'Calculator',
      installer: 'Install Chapri OS',
      settings: 'Preferences',
    },
    topbar: {
      workstation: 'Debian Workstation',
      explorer: 'Explorer',
      terminal: 'Terminal',
      telemetry: 'Telemetry',
      notes: 'Notes',
      drivers: 'Drivers',
      lockWorkstation: 'Lock Workstation',
      systemControls: 'System Controls',
    },
    launcher: {
      searchPlaceholder: 'Filter applications, Debian utilities, or drivers...',
      suiteTitle: 'Chapri OS · Debian 13 (Trixie) Suite',
      verifiedTag: 'DEBIAN-AMD64 // VBOX-READY',
      preferences: 'Preferences',
      lock: 'Lock',
      noResults: 'No matching applications.',
    },
    controlCenter: {
      title: 'System Controls',
      kernelBadge: 'KERNEL 6.12-DEBIAN',
      network: 'Network',
      bluetooth: 'Bluetooth',
      tone: 'Tone',
      backdrop: 'Backdrop',
      luminance: 'Luminance',
      outputGain: 'Output Gain',
      enabled: 'Enabled',
      disabled: 'Disabled',
      offline: 'Offline',
    },
    contextMenu: {
      openTerminal: 'Open Terminal',
      browseWorkspace: 'Browse Workspace',
      newNoteBuffer: 'New Note Buffer',
      cycleBackdrop: 'Cycle Backdrop',
      preferences: 'System Preferences',
    },
    lockScreen: {
      lockedStatus: 'DEBIAN WORKSTATION LOCKED',
      unlockSession: 'Unlock Session',
    },
    drivers: {
      title: 'Debian Kernel Drivers & VirtualBox Integration',
      subtitle: 'Active kernel modules, libinput mouse/keyboard handlers, and GitHub ISO build pipeline.',
      inputTestTitle: 'Live Mouse & Keyboard Driver Verifier',
      inputTestHint: 'Move pointer, click, or press any key inside this panel to verify Debian evdev/libinput events.',
      githubTitle: 'GitHub Actions ISO Compile',
      vboxTitle: 'VirtualBox Guest & VM Provisioning',
      loaded: 'LOADED',
      all: 'All Modules',
      input: 'Mouse & Keyboard',
      virtualbox: 'VirtualBox',
      display: 'Display',
      storage: 'Storage',
      network: 'Network',
    },
    settings: {
      accentTitle: 'Monochrome Accent Tone',
      accentSub: 'Select subtle metallic highlight tone for active indicators and charts.',
      backdropTitle: 'Architectural Backdrop',
      backdropSub: 'Low-glare matte dark surfaces engineered for Debian workstations.',
      highContrastTitle: 'High Contrast Surface Mode',
      highContrastSub: 'Eliminate window translucency for maximum text legibility.',
      languageTitle: 'OS Shell Language',
      languageSub: 'Switch desktop labels, menus, and system utilities across languages.',
      enabled: 'Enabled',
      standard: 'Standard',
    },
  },
  hi: {
    languageName: 'हिन्दी (Hindi)',
    shortCode: 'HI',
    apps: {
      files: 'फ़ाइल एक्सप्लोरर',
      terminal: 'टर्मिनल',
      monitor: 'सिस्टम मॉनिटर',
      notes: 'वर्कस्पेस नोट्स',
      software: 'APT पैकेज',
      drivers: 'ड्राइवर और VBox',
      browser: 'Chapri ब्राउज़र',
      calculator: 'कैलकुलेटर',
      installer: 'Chapri OS इंस्टॉल करें',
      settings: 'प्राथमिकताएं',
    },
    topbar: {
      workstation: 'Debian वर्कस्टेशन',
      explorer: 'फ़ाइलें',
      terminal: 'टर्मिनल',
      telemetry: 'टेलीमेट्री',
      notes: 'नोट्स',
      drivers: 'ड्राइवर्स',
      lockWorkstation: 'वर्कस्टेशन लॉक करें',
      systemControls: 'सिस्टम नियंत्रण',
    },
    launcher: {
      searchPlaceholder: 'ऐप्स, Debian यूटिलिटी या ड्राइवर खोजें...',
      suiteTitle: 'Chapri OS · Debian 13 (Trixie) सूट',
      verifiedTag: 'DEBIAN-AMD64 // VBOX-READY',
      preferences: 'प्राथमिकताएं',
      lock: 'लॉक',
      noResults: 'कोई ऐप नहीं मिला।',
    },
    controlCenter: {
      title: 'सिस्टम नियंत्रण',
      kernelBadge: 'KERNEL 6.12-DEBIAN',
      network: 'नेटवर्क',
      bluetooth: 'ब्लूटूथ',
      tone: 'टोन',
      backdrop: 'वॉलपेपर',
      luminance: 'चमक',
      outputGain: 'ऑडियो आउटपुट',
      enabled: 'सक्रिय',
      disabled: 'बंद',
      offline: 'ऑफ़लाइन',
    },
    contextMenu: {
      openTerminal: 'टर्मिनल खोलें',
      browseWorkspace: 'वर्कस्पेस देखें',
      newNoteBuffer: 'नया नोट खोलें',
      cycleBackdrop: 'वॉलपेपर बदलें',
      preferences: 'सिस्टम प्राथमिकताएं',
    },
    lockScreen: {
      lockedStatus: 'DEBIAN वर्कस्टेशन लॉक है',
      unlockSession: 'सत्र अनलॉक करें',
    },
    drivers: {
      title: 'Debian कर्नेल ड्राइवर और VirtualBox समर्थन',
      subtitle: 'माउस, कीबोर्ड, libinput, VirtualBox गेस्ट एडिशन और GitHub ISO बिल्ड पाइपलाइन।',
      inputTestTitle: 'लाइव माउस और कीबोर्ड ड्राइवर टेस्टर',
      inputTestHint: 'Debian evdev/libinput इवेंट जांचने के लिए माउस हिलाएं या कोई कुंजी दबाएं।',
      githubTitle: 'GitHub Actions ISO कंपाइल',
      vboxTitle: 'VirtualBox VM सेटअप',
      loaded: 'लोड',
      all: 'सभी मॉड्यूल',
      input: 'माउस और कीबोर्ड',
      virtualbox: 'VirtualBox',
      display: 'डिस्प्ले',
      storage: 'स्टोरेज',
      network: 'नेटवर्क',
    },
    settings: {
      accentTitle: 'मोनोक्रोम एक्सेंट टोन',
      accentSub: 'सक्रिय संकेतकों और चार्ट के लिए मेटैलिक हाइलाइट चुनें।',
      backdropTitle: 'आर्किटेक्चरल वॉलपेपर',
      backdropSub: 'Debian वर्कस्टेशन के लिए मैट डार्क सतहें।',
      highContrastTitle: 'हाई कंट्रास्ट मोड',
      highContrastSub: 'अधिक स्पष्टता के लिए पारदर्शिता कम करें।',
      languageTitle: 'OS शेल भाषा',
      languageSub: 'डेस्कटॉप लेबल और मेनू की भाषा तुरंत बदलें।',
      enabled: 'सक्रिय',
      standard: 'मानक',
    },
  },
  es: {
    languageName: 'Español',
    shortCode: 'ES',
    apps: {
      files: 'Explorador',
      terminal: 'Terminal',
      monitor: 'Monitor del Sistema',
      notes: 'Notas',
      software: 'Paquetes APT',
      drivers: 'Controladores y VBox',
      browser: 'Navegador Chapri',
      calculator: 'Calculadora',
      installer: 'Instalar Chapri OS',
      settings: 'Preferencias',
    },
    topbar: {
      workstation: 'Estación Debian',
      explorer: 'Archivos',
      terminal: 'Terminal',
      telemetry: 'Telemetría',
      notes: 'Notas',
      drivers: 'Controladores',
      lockWorkstation: 'Bloquear Estación',
      systemControls: 'Controles del Sistema',
    },
    launcher: {
      searchPlaceholder: 'Filtrar aplicaciones, Debian o controladores...',
      suiteTitle: 'Chapri OS · Suite Debian 13 (Trixie)',
      verifiedTag: 'DEBIAN-AMD64 // VBOX-READY',
      preferences: 'Preferencias',
      lock: 'Bloquear',
      noResults: 'Sin resultados.',
    },
    controlCenter: {
      title: 'Controles del Sistema',
      kernelBadge: 'KERNEL 6.12-DEBIAN',
      network: 'Red',
      bluetooth: 'Bluetooth',
      tone: 'Tono',
      backdrop: 'Fondo',
      luminance: 'Luminancia',
      outputGain: 'Volumen',
      enabled: 'Activado',
      disabled: 'Desactivado',
      offline: 'Desconectado',
    },
    contextMenu: {
      openTerminal: 'Abrir Terminal',
      browseWorkspace: 'Explorar Archivos',
      newNoteBuffer: 'Nueva Nota',
      cycleBackdrop: 'Cambiar Fondo',
      preferences: 'Preferencias del Sistema',
    },
    lockScreen: {
      lockedStatus: 'ESTACIÓN DEBIAN BLOQUEADA',
      unlockSession: 'Desbloquear Sesión',
    },
    drivers: {
      title: 'Controladores Debian y Soporte VirtualBox',
      subtitle: 'Módulos de kernel, ratón/teclado libinput y compilación ISO en GitHub.',
      inputTestTitle: 'Verificador de Ratón y Teclado',
      inputTestHint: 'Mueva el puntero, haga clic o pulse una tecla para probar evdev/libinput.',
      githubTitle: 'Compilación ISO en GitHub',
      vboxTitle: 'Aprovisionamiento VirtualBox',
      loaded: 'CARGADO',
      all: 'Todos',
      input: 'Ratón y Teclado',
      virtualbox: 'VirtualBox',
      display: 'Pantalla',
      storage: 'Almacenamiento',
      network: 'Red',
    },
    settings: {
      accentTitle: 'Tono de Acento Monocromo',
      accentSub: 'Seleccione el tono metálico para indicadores y gráficos.',
      backdropTitle: 'Fondo Arquitectónico',
      backdropSub: 'Superficies oscuras mate diseñadas para Debian.',
      highContrastTitle: 'Modo Alto Contraste',
      highContrastSub: 'Elimina la translucidez para máxima legibilidad.',
      languageTitle: 'Idioma del Shell OS',
      languageSub: 'Cambia menús y utilidades del sistema al instante.',
      enabled: 'Activado',
      standard: 'Estándar',
    },
  },
  de: {
    languageName: 'Deutsch',
    shortCode: 'DE',
    apps: {
      files: 'Datei-Explorer',
      terminal: 'Terminal',
      monitor: 'Systemmonitor',
      notes: 'Notizen',
      software: 'APT-Pakete',
      drivers: 'Treiber & VBox',
      browser: 'Chapri Browser',
      calculator: 'Rechner',
      installer: 'Chapri OS installieren',
      settings: 'Einstellungen',
    },
    topbar: {
      workstation: 'Debian-Workstation',
      explorer: 'Dateien',
      terminal: 'Terminal',
      telemetry: 'Telemetrie',
      notes: 'Notizen',
      drivers: 'Treiber',
      lockWorkstation: 'Workstation sperren',
      systemControls: 'Systemsteuerung',
    },
    launcher: {
      searchPlaceholder: 'Apps, Debian-Tools oder Treiber filtern...',
      suiteTitle: 'Chapri OS · Debian 13 (Trixie) Suite',
      verifiedTag: 'DEBIAN-AMD64 // VBOX-READY',
      preferences: 'Einstellungen',
      lock: 'Sperren',
      noResults: 'Keine Anwendungen gefunden.',
    },
    controlCenter: {
      title: 'Systemsteuerung',
      kernelBadge: 'KERNEL 6.12-DEBIAN',
      network: 'Netzwerk',
      bluetooth: 'Bluetooth',
      tone: 'Farbton',
      backdrop: 'Hintergrund',
      luminance: 'Helligkeit',
      outputGain: 'Lautstärke',
      enabled: 'Aktiv',
      disabled: 'Deaktiviert',
      offline: 'Offline',
    },
    contextMenu: {
      openTerminal: 'Terminal öffnen',
      browseWorkspace: 'Dateien öffnen',
      newNoteBuffer: 'Neue Notiz',
      cycleBackdrop: 'Hintergrund wechseln',
      preferences: 'Systemeinstellungen',
    },
    lockScreen: {
      lockedStatus: 'DEBIAN-WORKSTATION GESPERRT',
      unlockSession: 'Sitzung entsperren',
    },
    drivers: {
      title: 'Debian-Kerneltreiber & VirtualBox-Integration',
      subtitle: 'Aktive Module, libinput Maus/Tastatur-Treiber und GitHub ISO-Build.',
      inputTestTitle: 'Live Maus- & Tastatur-Treiberprüfung',
      inputTestHint: 'Maus bewegen, klicken oder Taste drücken, um evdev/libinput zu testen.',
      githubTitle: 'GitHub Actions ISO-Build',
      vboxTitle: 'VirtualBox-VM-Konfiguration',
      loaded: 'GELADEN',
      all: 'Alle Module',
      input: 'Maus & Tastatur',
      virtualbox: 'VirtualBox',
      display: 'Anzeige',
      storage: 'Speicher',
      network: 'Netzwerk',
    },
    settings: {
      accentTitle: 'Monochromer Akzentton',
      accentSub: 'Metallischen Akzentton für Indikatoren und Diagramme wählen.',
      backdropTitle: 'Architektur-Hintergrund',
      backdropSub: 'Matte dunkle Oberflächen für Debian-Workstations.',
      highContrastTitle: 'Hoher Kontrast',
      highContrastSub: 'Transparenz reduzieren für maximale Lesbarkeit.',
      languageTitle: 'OS-Shell-Sprache',
      languageSub: 'Systemmenüs und Desktop-Beschriftungen sofort umschalten.',
      enabled: 'Aktiv',
      standard: 'Standard',
    },
  },
};
