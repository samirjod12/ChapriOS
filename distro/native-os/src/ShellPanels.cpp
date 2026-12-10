#include "ShellPanels.h"
#include "X11Helper.h"

#include <QApplication>
#include <QContextMenuEvent>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFrame>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QIcon>
#include <QInputDialog>
#include <QKeyEvent>
#include <QLinearGradient>
#include <QMenu>
#include <QPaintEvent>
#include <QPainter>
#include <QProcess>
#include <QScreen>
#include <QShowEvent>
#include <QSlider>
#include <QStyle>
#include <QVBoxLayout>

namespace chapri {

namespace {

QPixmap loadLogo(const QString& primaryPath, const QString& fallbackPath = QString()) {
    QPixmap px(primaryPath);
    if (!px.isNull()) return px;
    if (!fallbackPath.isEmpty()) {
        QPixmap fb(fallbackPath);
        if (!fb.isNull()) return fb;
    }
    return {};
}

} // namespace

// ============================================================================
// DesktopSurface
// ============================================================================
DesktopSurface::DesktopSurface(ShellCallbacks cb, QWidget* parent)
    : QWidget(parent), cb_(std::move(cb)) {
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnBottomHint);
    setAttribute(Qt::WA_X11NetWmWindowTypeDesktop, true);

    circleLogo_ = loadLogo("/usr/share/pixmaps/chapri-circle-logo.png", "/usr/share/icons/hicolor/256x256/apps/chapri-os.png");

    const QRect screenRect = QGuiApplication::primaryScreen()->geometry();
    setGeometry(screenRect);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 52, 20, 84);

    iconsList_ = new QListWidget(this);
    iconsList_->setViewMode(QListWidget::IconMode);
    iconsList_->setIconSize(QSize(38, 38));
    iconsList_->setGridSize(QSize(96, 86));
    iconsList_->setResizeMode(QListWidget::Adjust);
    iconsList_->setMovement(QListWidget::Static);
    iconsList_->setFrameShape(QFrame::NoFrame);
    iconsList_->setStyleSheet("background: transparent; border: none; color: #e4e7eb; font-size: 11px;");
    layout->addWidget(iconsList_, 1);

    const QString desktopDir = QDir::homePath() + "/Desktop";
    QDir().mkpath(desktopDir);
    watcher_ = new QFileSystemWatcher({desktopDir}, this);
    connect(watcher_, &QFileSystemWatcher::directoryChanged, this, &DesktopSurface::reloadDesktopIcons);

    connect(iconsList_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* item) {
        const QString kind = item->data(Qt::UserRole + 1).toString();
        const QString target = item->data(Qt::UserRole).toString();
        if (kind == "builtin") {
            if (target == "files") cb_.launchApp(AppId::Files, QDir::homePath());
            else if (target == "terminal") cb_.launchApp(AppId::Terminal, QDir::homePath());
            else if (target == "installer") cb_.launchApp(AppId::Installer, "");
            else if (target == "drivers") cb_.launchApp(AppId::Drivers, "");
        } else {
            QFileInfo fi(target);
            if (fi.isDir()) cb_.launchApp(AppId::Files, target);
            else cb_.launchApp(AppId::Editor, target);
        }
    });

    reloadDesktopIcons();
}

void DesktopSurface::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    setX11WindowType(static_cast<std::uintptr_t>(winId()), WmWindowType::Desktop);
}

void DesktopSurface::setWallpaper(WallpaperMode mode) {
    wallpaper_ = mode;
    update();
}

void DesktopSurface::setAccent(AccentTone tone) {
    accent_ = tone;
    update();
}

void DesktopSurface::reloadDesktopIcons() {
    iconsList_->clear();

    auto addBuiltin = [this](const QString& title, const QString& id, QStyle::StandardPixmap sp) {
        auto* item = new QListWidgetItem(style()->standardIcon(sp), title, iconsList_);
        item->setData(Qt::UserRole, id);
        item->setData(Qt::UserRole + 1, "builtin");
    };

    addBuiltin("Install OS", "installer", QStyle::SP_DriveHDIcon);
    addBuiltin("File System", "files", QStyle::SP_DirHomeIcon);
    addBuiltin("Terminal", "terminal", QStyle::SP_CommandLink);
    addBuiltin("Drivers", "drivers", QStyle::SP_ComputerIcon);

    const QDir desktopDir(QDir::homePath() + "/Desktop");
    const auto entries = desktopDir.entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot, QDir::DirsFirst | QDir::Name);
    for (const QFileInfo& fi : entries) {
        if (fi.fileName().startsWith('.')) continue;
        const QStyle::StandardPixmap sp = fi.isDir() ? QStyle::SP_DirIcon : QStyle::SP_FileIcon;
        auto* item = new QListWidgetItem(style()->standardIcon(sp), fi.fileName(), iconsList_);
        item->setData(Qt::UserRole, fi.absoluteFilePath());
        item->setData(Qt::UserRole + 1, "disk");
    }
}

void DesktopSurface::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    if (wallpaper_ == WallpaperMode::SlateGradient) {
        QLinearGradient grad(0, 0, width(), height());
        grad.setColorAt(0.0, QColor("#121519"));
        grad.setColorAt(0.55, QColor("#090a0c"));
        grad.setColorAt(1.0, QColor("#0d1013"));
        p.fillRect(rect(), grad);
    } else {
        QLinearGradient grad(0, 0, 0, height());
        grad.setColorAt(0.0, QColor("#0b0c0e"));
        grad.setColorAt(1.0, QColor("#070809"));
        p.fillRect(rect(), grad);
    }

    if (wallpaper_ == WallpaperMode::CarbonGrid) {
        p.setPen(QPen(QColor(255, 255, 255, 7), 1));
        for (int x = 0; x < width(); x += 48) {
            p.drawLine(x, 0, x, height());
        }
        for (int y = 0; y < height(); y += 48) {
            p.drawLine(0, y, width(), y);
        }
    }

    if (!circleLogo_.isNull()) {
        p.save();
        p.setOpacity(0.045);
        const QPixmap scaled = circleLogo_.scaled(220, 220, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        p.drawPixmap((width() - scaled.width()) / 2, (height() - scaled.height()) / 2, scaled);
        p.restore();
    }
}

void DesktopSurface::contextMenuEvent(QContextMenuEvent* event) {
    QMenu menu(this);
    menu.addAction("Open Terminal", this, [this]() { cb_.launchApp(AppId::Terminal, QDir::homePath()); });
    menu.addAction("Open Files", this, [this]() { cb_.launchApp(AppId::Files, QDir::homePath()); });
    menu.addAction("New Folder on Desktop", this, [this]() {
        bool ok = false;
        const QString name = QInputDialog::getText(this, "New Desktop Folder", "Folder name:", QLineEdit::Normal, "Workspace", &ok);
        if (ok && !name.trimmed().isEmpty()) {
            QDir(QDir::homePath() + "/Desktop").mkdir(name.trimmed());
            reloadDesktopIcons();
        }
    });
    menu.addSeparator();
    menu.addAction("Wallpaper: Obsidian Matte", this, [this]() { cb_.setWallpaper(WallpaperMode::ObsidianMatte); });
    menu.addAction("Wallpaper: Carbon Grid", this, [this]() { cb_.setWallpaper(WallpaperMode::CarbonGrid); });
    menu.addAction("Wallpaper: Slate Gradient", this, [this]() { cb_.setWallpaper(WallpaperMode::SlateGradient); });
    menu.addSeparator();
    menu.addAction("System Settings", this, [this]() { cb_.launchApp(AppId::Settings, ""); });
    menu.addAction("Lock Workstation", this, [this]() { cb_.lockScreen(); });
    menu.exec(event->globalPos());
}

// ============================================================================
// TopBar (34px Top Status Bar)
// ============================================================================
TopBar::TopBar(SysInfoReader* reader, ShellCallbacks cb, QWidget* parent)
    : QWidget(parent), reader_(reader), cb_(std::move(cb)) {
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    setAttribute(Qt::WA_X11NetWmWindowTypeDock, true);

    const QRect screenRect = QGuiApplication::primaryScreen()->geometry();
    setGeometry(screenRect.x(), screenRect.y(), screenRect.width(), 34);
    setStyleSheet("background-color: #0a0b0d; border-bottom: 1px solid #262b31;");

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(12, 0, 12, 0);
    layout->setSpacing(10);

    // Circular Win/Launcher Logo Button
    auto* brandBtn = new QPushButton(this);
    brandBtn->setCursor(Qt::PointingHandCursor);
    brandBtn->setText("  CHAPRI OS");
    const QPixmap logo = loadLogo("/usr/share/pixmaps/chapri-circle-logo.png", "/usr/share/icons/hicolor/256x256/apps/chapri-os.png");
    if (!logo.isNull()) {
        brandBtn->setIcon(QIcon(logo));
        brandBtn->setIconSize(QSize(18, 18));
    }
    brandBtn->setStyleSheet(
        "QPushButton { background: transparent; border: none; color: #f4f4f5; font-family: 'JetBrains Mono', monospace; font-weight: 600; font-size: 11px; padding: 4px 6px; }"
        "QPushButton:hover { background: #14171a; border-radius: 6px; }"
    );
    connect(brandBtn, &QPushButton::clicked, this, [this]() { cb_.toggleStartMenu(); });
    layout->addWidget(brandBtn);

    auto addNav = [this, layout](const QString& text, AppId id) {
        auto* btn = new QPushButton(text, this);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setStyleSheet(
            "QPushButton { background: transparent; border: none; color: #9aa5b1; font-size: 11px; padding: 4px 8px; }"
            "QPushButton:hover { color: #ffffff; background: #14171a; border-radius: 5px; }"
        );
        connect(btn, &QPushButton::clicked, this, [this, id]() { cb_.launchApp(id, ""); });
        layout->addWidget(btn);
    };

    addNav("Explorer", AppId::Files);
    addNav("Terminal", AppId::Terminal);
    addNav("Monitor", AppId::Monitor);
    addNav("Editor", AppId::Editor);

    layout->addStretch(1);

    statsBtn_ = new QPushButton("CPU --% | MEM --G", this);
    statsBtn_->setCursor(Qt::PointingHandCursor);
    statsBtn_->setStyleSheet(
        "QPushButton { background: #14171a; border: 1px solid #262b31; border-radius: 5px; color: #d4d4d8; font-family: 'JetBrains Mono', monospace; font-size: 10px; padding: 3px 9px; }"
        "QPushButton:hover { background: #1d2126; color: #ffffff; }"
    );
    connect(statsBtn_, &QPushButton::clicked, this, [this]() { cb_.launchApp(AppId::Monitor, ""); });
    layout->addWidget(statsBtn_);

    auto* ccBtn = new QPushButton("Controls", this);
    ccBtn->setCursor(Qt::PointingHandCursor);
    ccBtn->setStyleSheet(
        "QPushButton { background: #14171a; border: 1px solid #262b31; border-radius: 5px; color: #d4d4d8; font-size: 11px; padding: 3px 9px; }"
        "QPushButton:hover { background: #1d2126; color: #ffffff; }"
    );
    connect(ccBtn, &QPushButton::clicked, this, [this]() { cb_.toggleControlCenter(); });
    layout->addWidget(ccBtn);

    auto* lockBtn = new QPushButton("Lock", this);
    lockBtn->setCursor(Qt::PointingHandCursor);
    lockBtn->setStyleSheet(
        "QPushButton { background: transparent; border: 1px solid #262b31; border-radius: 5px; color: #a1a1aa; font-size: 11px; padding: 3px 8px; }"
        "QPushButton:hover { background: #1d2126; color: #ffffff; }"
    );
    connect(lockBtn, &QPushButton::clicked, this, [this]() { cb_.lockScreen(); });
    layout->addWidget(lockBtn);

    clockLabel_ = new QLabel(this);
    clockLabel_->setStyleSheet("font-family: 'JetBrains Mono', monospace; font-size: 11px; color: #e4e7eb; border: none;");
    layout->addWidget(clockLabel_);

    timer_ = new QTimer(this);
    connect(timer_, &QTimer::timeout, this, &TopBar::updateStatus);
    timer_->start(1500);
    updateStatus();
}

void TopBar::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    setX11WindowType(static_cast<std::uintptr_t>(winId()), WmWindowType::Dock);
    setX11DockStrut(static_cast<std::uintptr_t>(winId()), 34, 0);
}

void TopBar::updateStatus() {
    const auto t = reader_->readTelemetry();
    statsBtn_->setText(QString("CPU %1% | MEM %2G").arg(t.cpuPercent).arg(t.usedMemGb, 0, 'f', 1));
    clockLabel_->setText(QDateTime::currentDateTime().toString("ddd MMM d  hh:mm AP"));
}

// ============================================================================
// DockBar (Bottom Floating Minimalist Dock with Circular Win Button)
// ============================================================================
DockBar::DockBar(ShellCallbacks cb, QWidget* parent)
    : QWidget(parent), cb_(std::move(cb)) {
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    setAttribute(Qt::WA_X11NetWmWindowTypeDock, true);
    setStyleSheet("background-color: #0e1012; border: 1px solid #262b31; border-radius: 14px;");

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(10, 7, 10, 7);
    layout->setSpacing(6);

    // Circular Chapri OS Win Button
    auto* winBtn = new QPushButton(this);
    winBtn->setFixedSize(38, 38);
    winBtn->setCursor(Qt::PointingHandCursor);
    winBtn->setToolTip("Chapri OS App Launcher");
    const QPixmap logo = loadLogo("/usr/share/pixmaps/chapri-circle-logo.png", "/usr/share/icons/hicolor/256x256/apps/chapri-os.png");
    if (!logo.isNull()) {
        winBtn->setIcon(QIcon(logo));
        winBtn->setIconSize(QSize(24, 24));
    } else {
        winBtn->setText("OS");
    }
    winBtn->setStyleSheet(
        "QPushButton { background: #14171a; border: 1px solid #262b31; border-radius: 10px; }"
        "QPushButton:hover { background: #1d2126; border-color: #4b5563; }"
    );
    connect(winBtn, &QPushButton::clicked, this, [this]() { cb_.toggleStartMenu(); });
    layout->addWidget(winBtn);

    auto* sep = new QFrame(this);
    sep->setFixedSize(1, 24);
    sep->setStyleSheet("background: #262b31; border: none;");
    layout->addWidget(sep);

    struct DockItemDef {
        QString label;
        AppId id;
    };
    const QList<DockItemDef> items = {
        {"Files", AppId::Files},
        {"Term", AppId::Terminal},
        {"Edit", AppId::Editor},
        {"CPU", AppId::Monitor},
        {"APT", AppId::Software},
        {"Drv", AppId::Drivers},
        {"Web", AppId::Browser},
        {"Inst", AppId::Installer},
        {"Prefs", AppId::Settings}
    };

    for (const auto& item : items) {
        auto* btn = new QPushButton(item.label, this);
        btn->setFixedHeight(38);
        btn->setMinimumWidth(46);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setStyleSheet(
            "QPushButton { background: #14171a; border: 1px solid #262b31; border-radius: 10px; color: #e4e7eb; font-family: 'JetBrains Mono', monospace; font-size: 11px; padding: 0 9px; }"
            "QPushButton:hover { background: #1d2126; border-color: #525c68; color: #ffffff; }"
        );
        connect(btn, &QPushButton::clicked, this, [this, item]() { cb_.launchApp(item.id, ""); });
        layout->addWidget(btn);
    }

    adjustSize();
    const QRect screenRect = QGuiApplication::primaryScreen()->geometry();
    move(screenRect.x() + (screenRect.width() - width()) / 2, screenRect.y() + screenRect.height() - height() - 10);
}

void DockBar::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    setX11WindowType(static_cast<std::uintptr_t>(winId()), WmWindowType::Dock);
    setX11DockStrut(static_cast<std::uintptr_t>(winId()), 0, height() + 14);
}

// ============================================================================
// StartMenuPopup
// ============================================================================
StartMenuPopup::StartMenuPopup(ShellCallbacks cb, QWidget* parent)
    : QWidget(parent), cb_(std::move(cb)) {
    setWindowFlags(Qt::Popup | Qt::FramelessWindowHint);
    setFixedSize(380, 420);
    setStyleSheet("StartMenuPopup { background-color: #0e1012; border: 1px solid #262b31; border-radius: 12px; }");

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(14, 14, 14, 14);
    layout->setSpacing(10);

    auto* header = new QLabel("CHAPRI OS // APPLICATION LAUNCHER", this);
    header->setStyleSheet("font-family: 'JetBrains Mono', monospace; font-size: 10px; color: #9aa5b1; border: none;");
    layout->addWidget(header);

    search_ = new QLineEdit(this);
    search_->setPlaceholderText("Filter applications...");
    connect(search_, &QLineEdit::textChanged, this, &StartMenuPopup::rebuildGrid);
    layout->addWidget(search_);

    gridContainer_ = new QWidget(this);
    gridContainer_->setStyleSheet("border: none;");
    layout->addWidget(gridContainer_, 1);

    auto* footer = new QHBoxLayout();
    auto* lockBtn = new QPushButton("Lock", this);
    auto* rebootBtn = new QPushButton("Reboot", this);
    auto* offBtn = new QPushButton("Shut Down", this);
    connect(lockBtn, &QPushButton::clicked, this, [this]() { hide(); cb_.lockScreen(); });
    connect(rebootBtn, &QPushButton::clicked, this, []() { QProcess::startDetached("systemctl", {"reboot"}); });
    connect(offBtn, &QPushButton::clicked, this, []() { QProcess::startDetached("systemctl", {"poweroff"}); });
    footer->addWidget(lockBtn);
    footer->addWidget(rebootBtn);
    footer->addWidget(offBtn);
    layout->addLayout(footer);

    rebuildGrid("");
}

void StartMenuPopup::rebuildGrid(const QString& filter) {
    if (gridContainer_->layout()) {
        QLayoutItem* item;
        while ((item = gridContainer_->layout()->takeAt(0)) != nullptr) {
            delete item->widget();
            delete item;
        }
        delete gridContainer_->layout();
    }

    auto* grid = new QGridLayout(gridContainer_);
    grid->setSpacing(8);

    struct AppDef { QString name; AppId id; };
    const QList<AppDef> apps = {
        {"Files", AppId::Files},
        {"Terminal", AppId::Terminal},
        {"Editor", AppId::Editor},
        {"Monitor", AppId::Monitor},
        {"Software (APT)", AppId::Software},
        {"Drivers", AppId::Drivers},
        {"Chromium Web", AppId::Browser},
        {"Install OS", AppId::Installer},
        {"Settings", AppId::Settings}
    };

    int idx = 0;
    for (const auto& a : apps) {
        if (!filter.isEmpty() && !a.name.contains(filter, Qt::CaseInsensitive)) continue;
        auto* btn = new QPushButton(a.name, gridContainer_);
        btn->setFixedHeight(64);
        btn->setCursor(Qt::PointingHandCursor);
        connect(btn, &QPushButton::clicked, this, [this, a]() {
            hide();
            cb_.launchApp(a.id, "");
        });
        grid->addWidget(btn, idx / 3, idx % 3);
        idx++;
    }
}

void StartMenuPopup::popupAtBottomLeft() {
    const QRect screenRect = QGuiApplication::primaryScreen()->geometry();
    move(screenRect.x() + 14, screenRect.y() + screenRect.height() - height() - 72);
    search_->clear();
    show();
    search_->setFocus();
}

// ============================================================================
// ControlCenterPopup
// ============================================================================
ControlCenterPopup::ControlCenterPopup(ShellCallbacks cb, QWidget* parent)
    : QWidget(parent), cb_(std::move(cb)) {
    setWindowFlags(Qt::Popup | Qt::FramelessWindowHint);
    setFixedSize(310, 290);
    setStyleSheet("ControlCenterPopup { background-color: #0e1012; border: 1px solid #262b31; border-radius: 12px; }");

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(14, 14, 14, 14);
    layout->setSpacing(10);

    auto* title = new QLabel("SYSTEM CONTROLS", this);
    title->setStyleSheet("font-family: 'JetBrains Mono', monospace; font-size: 10px; color: #9aa5b1; border: none;");
    layout->addWidget(title);

    layout->addWidget(new QLabel("Master Audio Volume (ALSA / Pulse)", this));
    auto* volSlider = new QSlider(Qt::Horizontal, this);
    volSlider->setRange(0, 100);
    volSlider->setValue(75);
    connect(volSlider, &QSlider::valueChanged, this, [](int val) {
        QProcess::startDetached("amixer", {"-q", "sset", "Master", QString("%1%").arg(val)});
    });
    layout->addWidget(volSlider);

    layout->addWidget(new QLabel("Display Brightness (xrandr)", this));
    auto* brightSlider = new QSlider(Qt::Horizontal, this);
    brightSlider->setRange(40, 100);
    brightSlider->setValue(100);
    connect(brightSlider, &QSlider::valueChanged, this, [](int val) {
        const double b = static_cast<double>(val) / 100.0;
        QProcess::startDetached("sh", {"-c", QString("OUT=$(xrandr --listmonitors | awk 'NR==2{print $NF}'); [ -n \"$OUT\" ] && xrandr --output \"$OUT\" --brightness %1").arg(b, 0, 'f', 2)});
    });
    layout->addWidget(brightSlider);

    layout->addWidget(new QLabel("Backdrop Surface", this));
    auto* wallRow = new QHBoxLayout();
    auto* w1 = new QPushButton("Obsidian", this);
    auto* w2 = new QPushButton("Grid", this);
    auto* w3 = new QPushButton("Slate", this);
    connect(w1, &QPushButton::clicked, this, [this]() { cb_.setWallpaper(WallpaperMode::ObsidianMatte); });
    connect(w2, &QPushButton::clicked, this, [this]() { cb_.setWallpaper(WallpaperMode::CarbonGrid); });
    connect(w3, &QPushButton::clicked, this, [this]() { cb_.setWallpaper(WallpaperMode::SlateGradient); });
    wallRow->addWidget(w1);
    wallRow->addWidget(w2);
    wallRow->addWidget(w3);
    layout->addLayout(wallRow);

    layout->addStretch(1);
}

void ControlCenterPopup::popupAtTopRight() {
    const QRect screenRect = QGuiApplication::primaryScreen()->geometry();
    move(screenRect.x() + screenRect.width() - width() - 12, screenRect.y() + 40);
    show();
}

// ============================================================================
// LockScreenOverlay
// ============================================================================
LockScreenOverlay::LockScreenOverlay(QWidget* parent)
    : QWidget(parent) {
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    setStyleSheet("LockScreenOverlay { background-color: #08090a; }");

    auto* layout = new QVBoxLayout(this);
    layout->setAlignment(Qt::AlignCenter);
    layout->setSpacing(14);

    auto* logoLbl = new QLabel(this);
    logoLbl->setAlignment(Qt::AlignCenter);
    const QPixmap fullLogo = loadLogo("/usr/share/pixmaps/chapri-logo-full.png", "/usr/share/pixmaps/chapri-circle-logo.png");
    if (!fullLogo.isNull()) {
        logoLbl->setPixmap(fullLogo.scaled(220, 140, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
    layout->addWidget(logoLbl);

    timeLabel_ = new QLabel(this);
    timeLabel_->setAlignment(Qt::AlignCenter);
    timeLabel_->setStyleSheet("font-size: 46px; font-weight: 300; color: #f4f4f5;");
    layout->addWidget(timeLabel_);

    dateLabel_ = new QLabel(this);
    dateLabel_->setAlignment(Qt::AlignCenter);
    dateLabel_->setStyleSheet("font-size: 13px; color: #a1a1aa;");
    layout->addWidget(dateLabel_);

    auto* userLbl = new QLabel("User: " + qEnvironmentVariable("USER", "chapri") + "  •  Debian Trixie", this);
    userLbl->setAlignment(Qt::AlignCenter);
    userLbl->setStyleSheet("font-family: 'JetBrains Mono', monospace; font-size: 11px; color: #71717a;");
    layout->addWidget(userLbl);

    auto* unlockBtn = new QPushButton("Unlock Workstation", this);
    unlockBtn->setObjectName("PrimaryBtn");
    unlockBtn->setFixedWidth(210);
    unlockBtn->setCursor(Qt::PointingHandCursor);
    connect(unlockBtn, &QPushButton::clicked, this, &QWidget::hide);
    layout->addWidget(unlockBtn, 0, Qt::AlignCenter);

    timer_ = new QTimer(this);
    connect(timer_, &QTimer::timeout, this, [this]() {
        timeLabel_->setText(QDateTime::currentDateTime().toString("hh:mm AP"));
        dateLabel_->setText(QDateTime::currentDateTime().toString("dddd, MMMM d"));
    });
    timer_->start(1000);
}

void LockScreenOverlay::activate() {
    setGeometry(QGuiApplication::primaryScreen()->geometry());
    timeLabel_->setText(QDateTime::currentDateTime().toString("hh:mm AP"));
    dateLabel_->setText(QDateTime::currentDateTime().toString("dddd, MMMM d"));
    showFullScreen();
    raise();
    activateWindow();
}

void LockScreenOverlay::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter || event->key() == Qt::Key_Escape) {
        hide();
        return;
    }
    QWidget::keyPressEvent(event);
}

} // namespace chapri
