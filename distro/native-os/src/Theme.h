#pragma once

#include <QString>

namespace chapri {

enum class WallpaperMode {
    ObsidianMatte,
    CarbonGrid,
    SlateGradient
};

enum class AccentTone {
    Platinum,
    Slate,
    Gunmetal,
    Titanium
};

inline QString accentHex(AccentTone tone) {
    switch (tone) {
        case AccentTone::Slate: return "#cbd5e1";
        case AccentTone::Gunmetal: return "#b8c4d0";
        case AccentTone::Titanium: return "#d6d3d1";
        case AccentTone::Platinum:
        default: return "#e4e7eb";
    }
}

inline QString buildAppStyleSheet(AccentTone tone) {
    const QString accent = accentHex(tone);
    return QString(R"(
        QWidget {
            background-color: #0e1012;
            color: #e4e7eb;
            font-family: 'Inter', 'DejaVu Sans', sans-serif;
            font-size: 12px;
        }
        QMainWindow, QDialog {
            background-color: #0e1012;
            border: 1px solid #262b31;
        }
        QFrame#Card {
            background-color: #14171a;
            border: 1px solid #262b31;
            border-radius: 8px;
        }
        QPushButton {
            background-color: #14171a;
            color: #e4e7eb;
            border: 1px solid #262b31;
            border-radius: 6px;
            padding: 6px 12px;
            font-weight: 500;
        }
        QPushButton:hover {
            background-color: #1d2126;
            border-color: #3e4650;
            color: #ffffff;
        }
        QPushButton:pressed {
            background-color: #262b31;
        }
        QPushButton#PrimaryBtn {
            background-color: %1;
            color: #08090a;
            border: 1px solid %1;
            font-weight: 600;
        }
        QPushButton#PrimaryBtn:hover {
            background-color: #ffffff;
        }
        QLineEdit, QPlainTextEdit, QTextEdit, QListWidget, QTreeView, QTableWidget {
            background-color: #08090a;
            color: #e4e7eb;
            border: 1px solid #262b31;
            border-radius: 6px;
            selection-background-color: #262b31;
            selection-color: #ffffff;
        }
        QHeaderView::section {
            background-color: #0a0b0d;
            color: #9aa5b1;
            border: none;
            border-bottom: 1px solid #262b31;
            padding: 6px 8px;
            font-family: 'JetBrains Mono', monospace;
            font-size: 11px;
        }
        QScrollBar:vertical {
            background: transparent;
            width: 6px;
        }
        QScrollBar::handle:vertical {
            background: #262b31;
            border-radius: 3px;
            min-height: 24px;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height: 0px;
        }
        QSlider::groove:horizontal {
            height: 4px;
            background: #262b31;
            border-radius: 2px;
        }
        QSlider::handle:horizontal {
            background: %1;
            width: 12px;
            height: 12px;
            margin: -4px 0;
            border-radius: 6px;
        }
        QTabWidget::pane {
            border: 1px solid #262b31;
            background: #0e1012;
        }
        QTabBar::tab {
            background: #0a0b0d;
            color: #9aa5b1;
            border: 1px solid #262b31;
            padding: 6px 12px;
            border-top-left-radius: 6px;
            border-top-right-radius: 6px;
        }
        QTabBar::tab:selected {
            background: #14171a;
            color: #ffffff;
            border-bottom-color: #14171a;
        }
        QMenu {
            background-color: #0e1012;
            border: 1px solid #262b31;
            padding: 4px;
        }
        QMenu::item {
            padding: 6px 18px;
            border-radius: 4px;
        }
        QMenu::item:selected {
            background-color: #1d2126;
            color: #ffffff;
        }
    )").arg(accent);
}

} // namespace chapri
