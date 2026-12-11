#include "ShellPanels.h"
#include "Apps.h"
#include "GlassRenderer.h"
#include "Icons.h"
#include "X11Helper.h"

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QColor>
#include <QContextMenuEvent>
#include <QDateTime>
#include <QDialog>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QFileInfoList>
#include <QFont>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QIcon>
#include <QImage>
#include <QInputDialog>
#include <QKeyEvent>
#include <QListWidget>
#include <QLocale>
#include <QMenu>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPixmap>
#include <QPlainTextEdit>
#include <QProcess>
#include <QScreen>
#include <QScrollArea>
#include <QSlider>
#include <QTime>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>

namespace chapri {

namespace {

constexpr double kHalfPi = 1.5707963267948966;

QString menuCss(bool dark) {
    return QString(
        "QMenu { background: %1; color: %2; border: 1px solid %3; border-radius: 10px; padding: 5px; font-family: 'Inter', sans-serif; font-size: 12px; }"
        "QMenu::item { padding: 6px 14px; border-radius: 6px; }"
        "QMenu::item:selected { background: #3B82F6; color: #FFFFFF; }"
        "QMenu::separator { height: 1px; background: %3; margin: 4px 8px; }"
    ).arg(
        dark ? "rgba(24,24,27,0.95)" : "rgba(255,255,255,0.95)",
        dark ? "#F4F4F5" : "#18181B",
        dark ? "rgba(255,255,255,0.14)" : "rgba(0,0,0,0.10)"
    );
}

QScreen* primaryScreenSafe() {
    return QGuiApplication::primaryScreen();
}

} // namespace

// ============================================================================
// TopBar (Exact 28px Liquid Glass Menu Bar)
// ============================================================================

TopBar::TopBar(
    SysInfoReader* reader,
    DesktopCustomization* prefs,
    WallpaperRenderer* wp,
    ShellCallbacks cb,
    QWidget* parent
)
    : QWidget(parent)
    , reader_(reader)
    , prefs_(prefs)
    , wp_(wp)
    , cb_(std::move(cb)) {
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    setAttribute(Qt::WA_TranslucentBackground, false);

    QRect screenGeo = primaryScreenSafe() ? primaryScreenSafe()->geometry() : QRect(0, 0, 1366, 768);
    setGeometry(screenGeo.x(), screenGeo.y(), screenGeo.width(), prefs_ ? prefs_->topBarHeight : 28);

    auto* lay = new QHBoxLayout(this);
    lay->setContentsMargins(10, 0, 12, 0);
    lay->setSpacing(4);

    appleBtn_ = new QPushButton(this);
    appleBtn_->setFixedSize(26, 22);
    appleBtn_->setCursor(Qt::PointingHandCursor);

    activeIconLbl_ = new QLabel(this);
    activeIconLbl_->setFixedSize(16, 16);
    activeTitleLbl_ = new QLabel("Thunar", this);

    lay->addWidget(appleBtn_);
    lay->addSpacing(2);
    lay->addWidget(activeIconLbl_);
    lay->addWidget(activeTitleLbl_);
    lay->addSpacing(4);

    auto makeMenuBtn = [&](const QString& label) {
        auto* b = new QPushButton(label, this);
        b->setCursor(Qt::PointingHandCursor);
        menuBtns_.append(b);
        lay->addWidget(b);
        return b;
    };

    auto* fileBtn = makeMenuBtn("File");
    auto* editBtn = makeMenuBtn("Edit");
    auto* goBtn   = makeMenuBtn("Go");
    auto* winBtn  = makeMenuBtn("Window");
    auto* sysBtn  = makeMenuBtn("System");

    lay->addStretch();

    restartBtn_ = new QPushButton("↻", this);
    restartBtn_->setToolTip("Restart Bar & Desktop Effects");
    searchBtn_ = new QPushButton("⌘", this);
    searchBtn_->setToolTip("Spotlight Search (Ctrl+K)");
    wifiBtn_ = new QPushButton("Wi-Fi", this);
    soundBtn_ = new QPushButton("♪", this);
    ccBtn_ = new QPushButton("⚙", this);
    ccBtn_->setToolTip("Control Center");
    batteryLbl_ = new QLabel("🔋", this);
    dateTimeLbl_ = new QLabel(this);

    for (auto* b : {restartBtn_, searchBtn_, wifiBtn_, soundBtn_, ccBtn_}) {
        b->setCursor(Qt::PointingHandCursor);
        lay->addWidget(b);
    }
    lay->addSpacing(4);
    lay->addWidget(batteryLbl_);
    lay->addSpacing(6);
    lay->addWidget(dateTimeLbl_);

    // Apple Menu
    connect(appleBtn_, &QPushButton::clicked, this, [this]() {
        QMenu m(this);
        m.setStyleSheet(menuCss(!prefs_ || prefs_->darkMode));
        connect(m.addAction("About This Linux"), &QAction::triggered, this, [this]() { if (cb_.showAbout) cb_.showAbout(); });
        m.addSeparator();
        connect(m.addAction("Customize Glass, Dock & Bar..."), &QAction::triggered, this, [this]() {
            if (cb_.launchApp) cb_.launchApp("settings", "customize");
        });
        connect(m.addAction("Linux Settings..."), &QAction::triggered, this, [this]() {
            if (cb_.launchApp) cb_.launchApp("settings", "");
        });
        connect(m.addAction("Liquid Glass Studio..."), &QAction::triggered, this, [this]() {
            if (cb_.launchApp) cb_.launchApp("liquidglass", "");
        });
        m.addSeparator();
        connect(m.addAction("Restart Desktop & Top Bar"), &QAction::triggered, this, [this]() {
            if (cb_.restartBarAndDesktop) cb_.restartBarAndDesktop();
        });
        connect(m.addAction("Lock Screen"), &QAction::triggered, this, [this]() {
            if (cb_.lockScreen) cb_.lockScreen();
        });
        m.exec(appleBtn_->mapToGlobal(QPoint(0, height())));
    });

    connect(fileBtn, &QPushButton::clicked, this, [this, fileBtn]() {
        QMenu m(this);
        m.setStyleSheet(menuCss(!prefs_ || prefs_->darkMode));
        connect(m.addAction("New Thunar Window"), &QAction::triggered, this, [this]() { if (cb_.launchApp) cb_.launchApp("finder", ""); });
        connect(m.addAction("Open Terminal"), &QAction::triggered, this, [this]() { if (cb_.launchApp) cb_.launchApp("terminal", ""); });
        m.exec(fileBtn->mapToGlobal(QPoint(0, height())));
    });
    connect(editBtn, &QPushButton::clicked, this, [this, editBtn]() {
        QMenu m(this);
        m.setStyleSheet(menuCss(!prefs_ || prefs_->darkMode));
        connect(m.addAction("Search Applications & Files..."), &QAction::triggered, this, [this]() { if (cb_.toggleSpotlight) cb_.toggleSpotlight(); });
        connect(m.addAction("Open Mousepad"), &QAction::triggered, this, [this]() { if (cb_.launchApp) cb_.launchApp("notes", ""); });
        m.exec(editBtn->mapToGlobal(QPoint(0, height())));
    });
    connect(goBtn, &QPushButton::clicked, this, [this, goBtn]() {
        QMenu m(this);
        m.setStyleSheet(menuCss(!prefs_ || prefs_->darkMode));
        connect(m.addAction("Thunar"), &QAction::triggered, this, [this]() { if (cb_.launchApp) cb_.launchApp("finder", ""); });
        connect(m.addAction("Applications"), &QAction::triggered, this, [this]() { if (cb_.toggleLaunchpad) cb_.toggleLaunchpad(); });
        connect(m.addAction("Firefox"), &QAction::triggered, this, [this]() { if (cb_.launchApp) cb_.launchApp("safari", ""); });
        connect(m.addAction("gThumb"), &QAction::triggered, this, [this]() { if (cb_.launchApp) cb_.launchApp("photos", ""); });
        m.exec(goBtn->mapToGlobal(QPoint(0, height())));
    });
    connect(winBtn, &QPushButton::clicked, this, [this, winBtn]() {
        QMenu m(this);
        m.setStyleSheet(menuCss(!prefs_ || prefs_->darkMode));
        connect(m.addAction(prefs_ && prefs_->darkMode ? "Switch to Light Mode" : "Switch to Dark Mode"), &QAction::triggered, this, [this]() {
            if (!prefs_) return;
            prefs_->darkMode = !prefs_->darkMode;
            prefs_->save();
            if (cb_.applyCustomization) cb_.applyCustomization();
        });
        connect(m.addAction(prefs_ && prefs_->showGlassPill ? "Hide Regular Glass Pill" : "Show Regular Glass Pill"), &QAction::triggered, this, [this]() {
            if (!prefs_) return;
            prefs_->showGlassPill = !prefs_->showGlassPill;
            prefs_->save();
            if (cb_.applyCustomization) cb_.applyCustomization();
        });
        connect(m.addAction("Customize Window Blur & Buttons..."), &QAction::triggered, this, [this]() {
            if (cb_.launchApp) cb_.launchApp("settings", "customize");
        });
        m.exec(winBtn->mapToGlobal(QPoint(0, height())));
    });
    connect(sysBtn, &QPushButton::clicked, this, [this, sysBtn]() {
        QMenu m(this);
        m.setStyleSheet(menuCss(!prefs_ || prefs_->darkMode));
        connect(m.addAction("Customize Appearance & Dock..."), &QAction::triggered, this, [this]() {
            if (cb_.launchApp) cb_.launchApp("settings", "customize");
        });
        connect(m.addAction("Restart Bar & Desktop Shell"), &QAction::triggered, this, [this]() {
            if (cb_.restartBarAndDesktop) cb_.restartBarAndDesktop();
        });
        m.addSeparator();
        connect(m.addAction("Regular Glass Preset"), &QAction::triggered, this, [this]() {
            if (!prefs_) return;
            prefs_->glass = GlassParams::regular();
            prefs_->save();
            if (cb_.applyCustomization) cb_.applyCustomization();
        });
        connect(m.addAction("Clear Glass Preset"), &QAction::triggered, this, [this]() {
            if (!prefs_) return;
            prefs_->glass = GlassParams::clear();
            prefs_->save();
            if (cb_.applyCustomization) cb_.applyCustomization();
        });
        connect(m.addAction("Frosted Glass Preset"), &QAction::triggered, this, [this]() {
            if (!prefs_) return;
            prefs_->glass = GlassParams::frosted();
            prefs_->save();
            if (cb_.applyCustomization) cb_.applyCustomization();
        });
        m.exec(sysBtn->mapToGlobal(QPoint(0, height())));
    });

    connect(restartBtn_, &QPushButton::clicked, this, [this]() {
        if (cb_.restartBarAndDesktop) cb_.restartBarAndDesktop();
    });
    connect(searchBtn_, &QPushButton::clicked, this, [this]() {
        if (cb_.toggleSpotlight) cb_.toggleSpotlight();
    });
    connect(wifiBtn_, &QPushButton::clicked, this, [this]() {
        if (cb_.launchApp) cb_.launchApp("settings", "wifi");
    });
    connect(soundBtn_, &QPushButton::clicked, this, [this]() {
        if (cb_.launchApp) cb_.launchApp("settings", "sound");
    });
    connect(ccBtn_, &QPushButton::clicked, this, [this]() {
        if (cb_.toggleControlCenter) cb_.toggleControlCenter();
    });

    timer_ = new QTimer(this);
    connect(timer_, &QTimer::timeout, this, &TopBar::updateClockAndStats);
    timer_->start(5000);

    setActiveApp("finder", "Thunar");
    updateClockAndStats();
    rebuildBarStyle();
}

void TopBar::setActiveApp(const QString& appKey, const QString& appTitle) {
    activeAppKey_ = appKey;
    activeAppTitle_ = appTitle;
    if (activeIconLbl_) activeIconLbl_->setPixmap(Icons::appPixmap(appKey, 15));
    if (activeTitleLbl_) activeTitleLbl_->setText(appTitle);
}

void TopBar::refreshAppearance() {
    QRect screenGeo = primaryScreenSafe() ? primaryScreenSafe()->geometry() : QRect(0, 0, 1366, 768);
    int h = prefs_ ? prefs_->topBarHeight : 28;
    setGeometry(screenGeo.x(), screenGeo.y(), screenGeo.width(), h);
    if (isVisible()) {
        setX11DockStrut(static_cast<std::uintptr_t>(winId()), h, 76);
    }
    lastBarSig_.clear();
    rebuildBarStyle();
    update();
}

void TopBar::rebuildBarStyle() {
    const bool dark = !prefs_ || prefs_->darkMode || prefs_->topBarGlassType == GlassType::Smoked;
    const QColor textCol = dark ? QColor("#FFFFFF") : QColor("#18181B");
    if (appleBtn_) {
        appleBtn_->setIcon(QIcon(Icons::appleLogoPixmap(14, textCol)));
        appleBtn_->setIconSize(QSize(14, 14));
    }

    const QString txtHex = dark ? "#FFFFFF" : "#18181B";
    const QString hovBg = dark ? "rgba(255,255,255,0.16)" : "rgba(0,0,0,0.10)";
    const QString btnCss = QString(
        "QPushButton { background: transparent; border: none; border-radius: 5px; color: %1; font-family: 'Inter', sans-serif; font-size: 12px; font-weight: 500; padding: 2px 7px; }"
        "QPushButton:hover { background: %2; }"
    ).arg(txtHex, hovBg);

    if (appleBtn_) appleBtn_->setStyleSheet(btnCss);
    for (auto* b : menuBtns_) b->setStyleSheet(btnCss);
    for (auto* b : {restartBtn_, searchBtn_, wifiBtn_, soundBtn_, ccBtn_}) b->setStyleSheet(btnCss);

    if (activeTitleLbl_) {
        activeTitleLbl_->setStyleSheet(QString("color: %1; font-family: 'Inter', sans-serif; font-size: 12px; font-weight: 700; background: transparent;").arg(txtHex));
    }
    if (dateTimeLbl_) {
        dateTimeLbl_->setStyleSheet(QString("color: %1; font-family: 'Inter', sans-serif; font-size: 12px; font-weight: 500; background: transparent;").arg(txtHex));
    }
    if (batteryLbl_) {
        batteryLbl_->setStyleSheet("color: #34D399; font-size: 12px; background: transparent;");
    }
}

void TopBar::paintEvent(QPaintEvent*) {
    if (!prefs_ || !wp_) return;
    QRect screenGeo = primaryScreenSafe() ? primaryScreenSafe()->geometry() : QRect(0, 0, width(), 768);
    const QImage& scene = wp_->renderToScene(screenGeo.size(), prefs_->wallpaper, prefs_->customWallpaperPath);
    QString sig = QString("%1_%2_%3_%4_%5_%6")
        .arg(width()).arg(height())
        .arg(static_cast<int>(prefs_->topBarGlassType))
        .arg(prefs_->topBarOpacity)
        .arg(prefs_->darkMode ? 1 : 0)
        .arg(static_cast<int>(prefs_->wallpaper));

    if (sig != lastBarSig_ || barGlassCache_.isNull()) {
        GlassParams gp = prefs_->resolvedPanelGlass(prefs_->topBarGlassType, prefs_->topBarOpacity);
        barGlassCache_ = GlassRenderer::renderGlassPanel(scene, QRect(0, 0, width(), height()), 0.0, gp, prefs_->darkMode);
        lastBarSig_ = sig;
    }

    QPainter p(this);
    if (!barGlassCache_.isNull()) p.drawImage(0, 0, barGlassCache_);
    const bool dark = prefs_->darkMode || prefs_->topBarGlassType == GlassType::Smoked;
    int alpha = qBound(30, prefs_->topBarOpacity * 2, 220);
    p.fillRect(rect(), dark ? QColor(14, 16, 22, alpha / 2) : QColor(248, 250, 255, alpha / 2));
    p.setPen(dark ? QColor(255, 255, 255, 34) : QColor(0, 0, 0, 24));
    p.drawLine(0, height() - 1, width(), height() - 1);
}

void TopBar::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    const std::uintptr_t wid = static_cast<std::uintptr_t>(winId());
    setX11WindowType(wid, WmWindowType::Dock);
    setX11DockStrut(wid, height(), 76);
}

void TopBar::updateClockAndStats() {
    dateTimeLbl_->setText(QDateTime::currentDateTime().toString("MMM d  HH:mm"));
}

// ============================================================================
// DesktopSurface (Wallpaper, Liquid Glass Clock, Free Drag Icons, Blue Marquee, Dock, Windows, Overlays)
// ============================================================================

DesktopSurface::DesktopSurface(
    SysInfoReader* reader,
    DesktopCustomization* prefs,
    WallpaperRenderer* wp,
    TopBar* topBar,
    QWidget* parent
)
    : QWidget(parent)
    , reader_(reader)
    , prefs_(prefs)
    , wp_(wp)
    , topBar_(topBar) {
    setWindowFlags(Qt::FramelessWindowHint);
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);

    QRect screenGeo = primaryScreenSafe() ? primaryScreenSafe()->geometry() : QRect(0, 0, 1366, 768);
    setGeometry(screenGeo);

    savedPositions_ = DesktopMetadataStore::loadPositions();
    tagsStore_ = DesktopMetadataStore::loadTags();

    watcher_ = new QFileSystemWatcher(this);
    QString deskDir = QDir::homePath() + "/Desktop";
    QDir().mkpath(deskDir);
    watcher_->addPath(deskDir);
    watcher_->addPath(TrashHelper::filesDir());
    connect(watcher_, &QFileSystemWatcher::directoryChanged, this, [this]() { reloadDesktopIcons(); });

    clockTimer_ = new QTimer(this);
    connect(clockTimer_, &QTimer::timeout, this, [this]() {
        QString cur = QTime::currentTime().toString("HH:mm");
        if (cur != lastClockTime_) {
            clockCache_ = QImage();
            update();
        }
    });
    clockTimer_->start(5000);

    dockAnimTimer_ = new QTimer(this);
    dockAnimTimer_->setInterval(16);
    connect(dockAnimTimer_, &QTimer::timeout, this, &DesktopSurface::updateDockMagnification);

    qApp->installEventFilter(this);

    reloadDesktopIcons();
    updateDockMagnification();
}

void DesktopSurface::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    setX11WindowType(static_cast<std::uintptr_t>(winId()), WmWindowType::Desktop);
}

void DesktopSurface::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    clockCache_ = QImage();
    dockGlassCache_ = QImage();
    pillCache_ = QImage();
    layoutDesktopDefaults();
    for (auto* w : windows_) {
        w->updateDesktopBounds(safeWindowArea());
    }
    update();
}

QRect DesktopSurface::safeWindowArea() const {
    int top = (prefs_ ? prefs_->topBarHeight : 28) + 6;
    int bottom = height() - ((prefs_ ? prefs_->dockIconSize : 52) + 34);
    return QRect(10, top, qMax(300, width() - 20), qMax(240, bottom - top));
}

void DesktopSurface::applyCustomization() {
    if (topBar_) topBar_->refreshAppearance();
    clockCache_ = QImage();
    dockGlassCache_ = QImage();
    pillCache_ = QImage();
    for (auto* w : windows_) {
        w->refreshGlass();
    }
    update();
}

void DesktopSurface::restartShellEffects() {
    lastClockTime_.clear();
    clockCache_ = QImage();
    dockGlassCache_ = QImage();
    pillCache_ = QImage();
    reloadDesktopIcons();
    applyCustomization();
}

void DesktopSurface::reloadDesktopIcons() {
    items_.clear();

    DesktopItem rootDisk;
    rootDisk.id = "virtual://root";
    rootDisk.label = "Linux Root (/)";
    rootDisk.iconKind = "disk";
    rootDisk.realPath = "/";
    rootDisk.isVirtual = true;
    rootDisk.isDir = true;
    items_.append(rootDisk);

    QString deskDir = QDir::homePath() + "/Desktop";
    QDir d(deskDir);
    QFileInfoList entries = d.entryInfoList(QDir::NoDotAndDotDot | QDir::AllEntries, QDir::DirsFirst | QDir::Name);
    for (const QFileInfo& fi : entries) {
        DesktopItem it;
        it.id = fi.absoluteFilePath();
        it.label = fi.fileName();
        it.iconKind = Icons::fileKindForPath(fi.absoluteFilePath());
        it.badge = Icons::badgeForPath(fi.absoluteFilePath());
        it.realPath = fi.absoluteFilePath();
        it.isDir = fi.isDir();
        items_.append(it);
    }

    DesktopItem lgApp;
    lgApp.id = "virtual://liquidglass";
    lgApp.label = "Liquid Glass Studio";
    lgApp.iconKind = "app:liquidglass";
    lgApp.appLaunch = "liquidglass";
    lgApp.isVirtual = true;
    items_.append(lgApp);

    layoutDesktopDefaults();
    updateDockMagnification();
    update();
}

void DesktopSurface::layoutDesktopDefaults() {
    const int topStart = (prefs_ ? prefs_->topBarHeight : 28) + 22;
    const int slotH = 104;
    const int slotW = 94;
    const int rightX = qMax(24, width() - slotW - 18);
    int maxRows = qMax(1, (height() - topStart - 96) / slotH);

    for (int i = 0; i < items_.size(); ++i) {
        auto& item = items_[i];
        if (savedPositions_.contains(item.id)) {
            QPoint p = savedPositions_.value(item.id);
            p.setX(qBound(12, p.x(), qMax(12, width() - slotW - 8)));
            p.setY(qBound(topStart - 10, p.y(), qMax(topStart, height() - 165)));
            item.pos = p;
        } else {
            int col = i / maxRows;
            int row = i % maxRows;
            item.pos = QPoint(qMax(16, rightX - col * (slotW + 10)), topStart + row * slotH);
        }
    }
}

void DesktopSurface::sortDesktopIcons(const QString& by) {
    if (by == "grid") {
        savedPositions_.clear();
    } else if (by == "name") {
        std::sort(items_.begin(), items_.end(), [](const DesktopItem& a, const DesktopItem& b) {
            return a.label.toLower() < b.label.toLower();
        });
        savedPositions_.clear();
    } else if (by == "type") {
        std::sort(items_.begin(), items_.end(), [](const DesktopItem& a, const DesktopItem& b) {
            if (a.isDir != b.isDir) return a.isDir > b.isDir;
            return a.iconKind < b.iconKind;
        });
        savedPositions_.clear();
    } else if (by == "modified") {
        std::sort(items_.begin(), items_.end(), [](const DesktopItem& a, const DesktopItem& b) {
            return QFileInfo(a.realPath).lastModified() > QFileInfo(b.realPath).lastModified();
        });
        savedPositions_.clear();
    }
    layoutDesktopDefaults();
    for (const auto& it : items_) savedPositions_[it.id] = it.pos;
    DesktopMetadataStore::savePositions(savedPositions_);
    update();
}

QRect DesktopSurface::iconRectAt(const DesktopItem& item) const {
    return QRect(item.pos.x(), item.pos.y(), 92, 94);
}

int DesktopSurface::hitTestDesktopIcon(const QPoint& pt) const {
    for (int i = items_.size() - 1; i >= 0; --i) {
        if (iconRectAt(items_[i]).contains(pt)) return i;
    }
    return -1;
}

void DesktopSurface::updateDockMagnification() {
    dockSlots_.clear();
    const int baseSize = prefs_ ? prefs_->dockIconSize : 52;
    const QStringList pinned = prefs_ ? prefs_->pinnedApps : DesktopCustomization().pinnedApps;

    for (const QString& key : pinned) {
        DockSlot ds;
        ds.key = key;
        ds.label = appMetaForKey(key).label;
        dockSlots_.append(ds);
    }

    // Minimized windows
    for (GlassWindow* w : windows_) {
        if (w->isMinimizedToDock()) {
            DockSlot ds;
            ds.key = w->appKey();
            ds.label = w->title();
            ds.isMinimizedWin = true;
            ds.winPtr = w;
            dockSlots_.append(ds);
        }
    }

    // Trash
    DockSlot tr;
    tr.key = TrashHelper::itemCount() > 0 ? "trash-full" : "trash";
    tr.label = TrashHelper::itemCount() > 0 ? QString("Trash (%1)").arg(TrashHelper::itemCount()) : "Trash";
    tr.isTrash = true;
    dockSlots_.append(tr);

    // Compute layout rects + cosine wave magnification
    const int gap = 9;
    const int sepGap = 14;
    const int padX = 12;
    const int slotCount = static_cast<int>(dockSlots_.size());
    int totalW = padX * 2 + slotCount * baseSize + (slotCount - 1) * gap + sepGap;
    int dockH = baseSize + 18;
    int startX = (width() - totalW) / 2;
    int dockY = height() - dockH - 10;

    int curX = startX + padX;
    bool animMore = false;
    hoveredDockIdx_ = -1;

    for (int i = 0; i < dockSlots_.size(); ++i) {
        if (dockSlots_[i].isTrash) curX += sepGap;
        QRect r(curX, dockY + 8, baseSize, baseSize);
        dockSlots_[i].baseRect = r;
        double target = 1.0;
        if (dockHovered_ && prefs_ && prefs_->dockMagnification) {
            int cx = r.center().x();
            int dist = std::abs(dockMousePos_.x() - cx);
            if (dist < 128) {
                double p = std::cos((static_cast<double>(dist) / 128.0) * kHalfPi);
                target = 1.0 + p * p * 0.28;
            }
        }
        if (dockHovered_ && r.adjusted(-4, -14, 4, 8).contains(dockMousePos_)) {
            hoveredDockIdx_ = i;
        }
        if (dockSlots_[i].isTrash && trashDropHover_) target = 1.24;
        dockSlots_[i].scale = target;
        curX += baseSize + gap;
    }

    if (animMore && !dockAnimTimer_->isActive()) dockAnimTimer_->start();
}

QRect DesktopSurface::dockOuterRect() const {
    if (dockSlots_.isEmpty()) return QRect(width() / 2 - 200, height() - 78, 400, 68);
    int left = dockSlots_.first().baseRect.left() - 12;
    int right = dockSlots_.last().baseRect.right() + 12;
    int baseSize = prefs_ ? prefs_->dockIconSize : 52;
    int top = dockSlots_.first().baseRect.top() - 8;
    return QRect(left, top, right - left, baseSize + 18);
}

int DesktopSurface::hitTestDockItem(const QPoint& pt) const {
    for (int i = 0; i < dockSlots_.size(); ++i) {
        if (dockSlots_[i].baseRect.adjusted(-4, -18, 4, 10).contains(pt)) return i;
    }
    return -1;
}

void DesktopSurface::paintEvent(QPaintEvent*) {
    if (!prefs_ || !wp_) return;
    const QImage& scene = wp_->renderToScene(size(), prefs_->wallpaper, prefs_->customWallpaperPath);

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);
    p.drawImage(rect(), scene);

    // 1. Liquid Glass Clock (exact match: "11 Friday" + 84px refracted HH:mm)
    {
        QDateTime now = QDateTime::currentDateTime();
        QString timeStr = now.toString("HH:mm");
        QString dateStr = QString("%1  %2").arg(now.date().day()).arg(QLocale().dayName(now.date().dayOfWeek()));

        int topOffset = (prefs_ ? prefs_->topBarHeight : 28) + 84;
        p.setFont(QFont("Inter", 13, QFont::DemiBold));
        p.setPen(QColor(255, 255, 255, 118));
        p.drawText(QRect(0, topOffset, width(), 24), Qt::AlignCenter, dateStr);

        QRect clockRect((width() - 320) / 2, topOffset + 24, 320, 96);
        QString sig = QString("%1_%2_%3").arg(timeStr).arg(width()).arg(static_cast<int>(prefs_->wallpaper));
        if (clockCache_.isNull() || sig != lastClockSig_) {
            clockCache_ = GlassRenderer::renderMaskedClock(scene, clockRect, timeStr, prefs_->glass);
            lastClockTime_ = timeStr;
            lastClockSig_ = sig;
        }
        p.drawImage(clockRect.topLeft(), clockCache_);
    }

    // 2. Desktop Icons
    for (const auto& item : items_) {
        QRect r = iconRectAt(item);
        bool sel = selectedIds_.contains(item.id);
        if (sel) {
            p.save();
            p.setBrush(QColor(59, 130, 246, 72));
            p.setPen(QPen(QColor(96, 165, 250, 195), 1.2));
            p.drawRoundedRect(r, 10, 10);
            p.restore();
        }

        QPixmap px;
        if (item.iconKind.startsWith("app:")) {
            px = Icons::appPixmap(item.iconKind.mid(4), 52);
        } else {
            px = Icons::filePixmap(item.iconKind, 52, item.badge);
        }
        p.drawPixmap(r.x() + (r.width() - 52) / 2, r.y() + 6, 52, 52, px);

        // Tag dots if any
        QStringList tags = tagsStore_.value(item.realPath);
        if (!tags.isEmpty()) {
            int tx = r.right() - 16;
            for (const QString& tg : tags.mid(0, 3)) {
                p.setBrush(QColor(tg == "red" ? "#EF4444" : tg == "orange" ? "#F97316" : tg == "yellow" ? "#EAB308" : tg == "green" ? "#22C55E" : tg == "blue" ? "#3B82F6" : "#A855F7"));
                p.setPen(Qt::NoPen);
                p.drawEllipse(tx, r.y() + 8, 7, 7);
                tx -= 9;
            }
        }

        QRect lblRect(r.x() + 2, r.y() + 60, r.width() - 4, 30);
        p.setFont(QFont("Inter", 10, QFont::Medium));
        // Drop shadow for legibility
        p.setPen(QColor(0, 0, 0, 190));
        p.drawText(lblRect.translated(0, 1), Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap, item.label);
        p.setPen(Qt::white);
        p.drawText(lblRect, Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap, item.label);
    }

    // 3. Draggable "Regular Glass" Optical Pill (when toggled on)
    if (prefs_->showGlassPill) {
        if (pillPos_.isNull()) pillPos_ = QPoint(qMax(24, width() / 2 - 150), qMax(140, height() - 210));
        QRect pillRect(pillPos_.x(), pillPos_.y(), 300, 96);
        QString psig = QString("%1_%2_%3_%4_%5")
            .arg(pillRect.x()).arg(pillRect.y())
            .arg(prefs_->glass.refraction, 0, 'f', 2)
            .arg(prefs_->glass.blurRadius, 0, 'f', 1)
            .arg(static_cast<int>(prefs_->wallpaper));
        if (pillCache_.isNull() || psig != lastPillSig_) {
            pillCache_ = GlassRenderer::renderGlassPanel(scene, pillRect, 48.0, prefs_->glass, prefs_->darkMode);
            lastPillSig_ = psig;
        }
        p.drawImage(pillRect.topLeft(), pillCache_);
        p.setPen(QColor(255, 255, 255, 230));
        p.setFont(QFont("Inter", 13, QFont::DemiBold));
        p.drawText(pillRect, Qt::AlignCenter,
                   QString("%1 Glass").arg(prefs_->glass.preset.left(1).toUpper() + prefs_->glass.preset.mid(1)));
    }

    // 4. Floating Magnified Liquid Glass Dock
    updateDockMagnification();
    QRect dRect = dockOuterRect();
    QString dsig = QString("%1_%2_%3_%4_%5_%6")
        .arg(dRect.x()).arg(dRect.y()).arg(dRect.width()).arg(dRect.height())
        .arg(prefs_->dockCornerRadius).arg(static_cast<int>(prefs_->dockGlassType) * 100 + prefs_->dockOpacity);
    if (dockGlassCache_.isNull() || dsig != lastDockSig_) {
        GlassParams dp = prefs_->resolvedPanelGlass(prefs_->dockGlassType, prefs_->dockOpacity);
        dockGlassCache_ = GlassRenderer::renderGlassPanel(scene, dRect, prefs_->dockCornerRadius, dp, prefs_->darkMode);
        lastDockSig_ = dsig;
    }
    p.drawImage(dRect.topLeft(), dockGlassCache_);
    p.setPen(QPen(QColor(255, 255, 255, prefs_->darkMode ? 45 : 110), 1.0));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(QRectF(dRect).adjusted(0.5, 0.5, -0.5, -0.5), prefs_->dockCornerRadius, prefs_->dockCornerRadius);

    // Dock divider + icons + active dots + tooltip
    for (int i = 0; i < dockSlots_.size(); ++i) {
        const auto& slot = dockSlots_[i];
        if (slot.isTrash) {
            int divX = slot.baseRect.left() - 7;
            p.setPen(QColor(255, 255, 255, 65));
            p.drawLine(divX, dRect.top() + 14, divX, dRect.bottom() - 14);
        }

        double sc = slot.scale;
        int sz = static_cast<int>(std::lround(slot.baseRect.width() * sc));
        int lift = static_cast<int>(std::lround((sc - 1.0) * 18.0));
        QRect drawR(slot.baseRect.center().x() - sz / 2, slot.baseRect.bottom() - sz - lift, sz, sz);
        QPixmap pm = Icons::appPixmap(slot.key, sz);
        p.drawPixmap(drawR, pm);

        // Running dot
        bool running = (slot.key == "finder");
        for (const auto* w : windows_) {
            if (w->appKey() == slot.key) { running = true; break; }
        }
        if (running && !slot.isTrash) {
            p.setBrush(QColor(255, 255, 255, 235));
            p.setPen(Qt::NoPen);
            p.drawEllipse(slot.baseRect.center().x() - 2, dRect.bottom() - 6, 4, 4);
        }

        // Hover tooltip pill above icon (exact screenshot 2 match)
        if (i == hoveredDockIdx_) {
            p.setFont(QFont("Inter", 11, QFont::Medium));
            int tw = p.fontMetrics().horizontalAdvance(slot.label) + 18;
            QRect tipR(slot.baseRect.center().x() - tw / 2, drawR.top() - 32, tw, 24);
            p.setBrush(QColor(24, 24, 27, 225));
            p.setPen(QColor(255, 255, 255, 34));
            p.drawRoundedRect(tipR, 7, 7);
            p.setPen(Qt::white);
            p.drawText(tipR, Qt::AlignCenter, slot.label);
        }
    }

    // 5. Windows-style Left-Click Hold Blue Selection Box
    if (marqueeActive_) {
        QRect mr = QRect(marqueeOrigin_, marqueeCurrent_).normalized();
        p.setBrush(QColor(59, 130, 246, 56));
        p.setPen(QPen(QColor(59, 130, 246, 225), 1.5));
        p.drawRoundedRect(mr, 3, 3);
    }
}

bool DesktopSurface::eventFilter(QObject* watched, QEvent* event) {
    if (event->type() == QEvent::MouseButtonPress) {
        QWidget* w = qobject_cast<QWidget*>(watched);
        while (w && w != this) {
            if (auto* gw = qobject_cast<GlassWindow*>(w)) {
                focusWindow(gw);
                break;
            }
            w = w->parentWidget();
        }
    }
    return QWidget::eventFilter(watched, event);
}

void DesktopSurface::mousePressEvent(QMouseEvent* event) {
    setFocus();
    const QPoint pt = event->position().toPoint();

    if (event->button() == Qt::LeftButton) {
        // 1. Check Dock click
        int di = hitTestDockItem(pt);
        if (di >= 0) {
            const auto& slot = dockSlots_[di];
            if (slot.isMinimizedWin && slot.winPtr) {
                slot.winPtr->setMinimizedToDock(false);
                focusWindow(slot.winPtr);
            } else if (slot.isTrash) {
                launchApp("trash");
            } else {
                launchApp(slot.key);
            }
            update();
            return;
        }

        // 2. Check Desktop Glass Pill
        if (prefs_->showGlassPill && QRect(pillPos_.x(), pillPos_.y(), 300, 96).contains(pt)) {
            draggingPill_ = true;
            pillDragOffset_ = pt - pillPos_;
            setCursor(Qt::ClosedHandCursor);
            return;
        }

        // 3. Check Desktop Icon
        int idx = hitTestDesktopIcon(pt);
        if (idx >= 0) {
            const QString id = items_[idx].id;
            bool ctrl = (event->modifiers() & Qt::ControlModifier) || (event->modifiers() & Qt::ShiftModifier);
            if (!ctrl && !selectedIds_.contains(id)) {
                selectedIds_.clear();
            }
            selectedIds_.insert(id);

            draggingIcons_ = true;
            iconDragStart_ = pt;
            dragInitialPositions_.clear();
            for (const auto& item : items_) {
                if (selectedIds_.contains(item.id)) dragInitialPositions_.insert(item.id, item.pos);
            }
            update();
            return;
        }

        // 4. Empty Desktop -> Start Windows-style Blue Box Selection
        if (!(event->modifiers() & Qt::ControlModifier)) {
            selectedIds_.clear();
        }
        marqueeActive_ = true;
        marqueeOrigin_ = pt;
        marqueeCurrent_ = pt;
        update();
    }
}

void DesktopSurface::mouseMoveEvent(QMouseEvent* event) {
    const QPoint pt = event->position().toPoint();

    // Update dock hover magnification
    QRect dRect = dockOuterRect().adjusted(-16, -24, 16, 12);
    bool nowDockHover = dRect.contains(pt);
    if (nowDockHover || dockHovered_) {
        dockHovered_ = nowDockHover;
        dockMousePos_ = pt;
        update();
    }

    if (draggingPill_) {
        QPoint np = pt - pillDragOffset_;
        np.setX(qBound(12, np.x(), qMax(12, width() - 312)));
        np.setY(qBound((prefs_ ? prefs_->topBarHeight : 28) + 8, np.y(), qMax(120, height() - 180)));
        pillPos_ = np;
        update();
        return;
    }

    if (draggingIcons_) {
        QPoint delta = pt - iconDragStart_;
        int minTop = (prefs_ ? prefs_->topBarHeight : 28) + 8;
        for (auto& item : items_) {
            if (dragInitialPositions_.contains(item.id)) {
                QPoint base = dragInitialPositions_.value(item.id);
                QPoint np = base + delta;
                np.setX(qBound(8, np.x(), qMax(8, width() - 98)));
                np.setY(qBound(minTop, np.y(), qMax(minTop, height() - 104)));
                item.pos = np;
            }
        }
        // Check drag over Dock Trash
        bool overTrash = false;
        if (!dockSlots_.isEmpty() && dockSlots_.last().isTrash) {
            overTrash = dockSlots_.last().baseRect.adjusted(-10, -24, 10, 14).contains(pt);
        }
        trashDropHover_ = overTrash;
        update();
        return;
    }

    if (marqueeActive_) {
        marqueeCurrent_ = pt;
        QRect mr = QRect(marqueeOrigin_, marqueeCurrent_).normalized();
        selectedIds_.clear();
        for (const auto& item : items_) {
            if (mr.intersects(iconRectAt(item))) {
                selectedIds_.insert(item.id);
            }
        }
        update();
        return;
    }
}

void DesktopSurface::mouseReleaseEvent(QMouseEvent* event) {
    if (draggingPill_) {
        draggingPill_ = false;
        setCursor(Qt::ArrowCursor);
    }

    if (draggingIcons_) {
        draggingIcons_ = false;
        if (trashDropHover_) {
            trashDropHover_ = false;
            bool moved = false;
            for (const auto& item : items_) {
                if (selectedIds_.contains(item.id) && !item.isVirtual) {
                    if (TrashHelper::moveToTrash(item.realPath)) moved = true;
                }
            }
            if (moved) {
                selectedIds_.clear();
                reloadDesktopIcons();
                update();
                return;
            }
        }
        for (const auto& item : items_) {
            if (selectedIds_.contains(item.id)) {
                savedPositions_.insert(item.id, item.pos);
            }
        }
        DesktopMetadataStore::savePositions(savedPositions_);
        update();
    }

    if (marqueeActive_) {
        marqueeActive_ = false;
        update();
    }
    QWidget::mouseReleaseEvent(event);
}

void DesktopSurface::mouseDoubleClickEvent(QMouseEvent* event) {
    int idx = hitTestDesktopIcon(event->position().toPoint());
    if (idx < 0) return;
    const auto& item = items_[idx];
    if (!item.appLaunch.isEmpty()) {
        launchApp(item.appLaunch);
    } else if (item.isDir) {
        launchApp("finder", item.realPath);
    } else {
        openFile(item.realPath);
    }
}

void DesktopSurface::contextMenuEvent(QContextMenuEvent* event) {
    int idx = hitTestDesktopIcon(event->pos());
    if (idx >= 0 && !selectedIds_.contains(items_[idx].id)) {
        selectedIds_.clear();
        selectedIds_.insert(items_[idx].id);
        update();
    }
    showDesktopContextMenu(event->globalPos(), idx);
}

void DesktopSurface::keyPressEvent(QKeyEvent* event) {
    if ((event->modifiers() & Qt::ControlModifier) && event->key() == Qt::Key_K) {
        toggleSpotlight();
        return;
    }
    if (event->key() == Qt::Key_Space && !selectedIds_.isEmpty()) {
        for (const auto& item : items_) {
            if (selectedIds_.contains(item.id) && !item.realPath.isEmpty()) {
                openQuickLook(item.realPath);
                return;
            }
        }
    }
    if (event->key() == Qt::Key_Delete && !selectedIds_.isEmpty()) {
        bool changed = false;
        for (const auto& item : items_) {
            if (selectedIds_.contains(item.id) && !item.isVirtual) {
                if (TrashHelper::moveToTrash(item.realPath)) changed = true;
            }
        }
        if (changed) {
            selectedIds_.clear();
            reloadDesktopIcons();
        }
    }
    if (event->key() == Qt::Key_Return && !selectedIds_.isEmpty()) {
        for (const auto& item : items_) {
            if (selectedIds_.contains(item.id)) {
                if (!item.appLaunch.isEmpty()) launchApp(item.appLaunch);
                else if (item.isDir) launchApp("finder", item.realPath);
                else openFile(item.realPath);
                break;
            }
        }
    }
}

void DesktopSurface::showDesktopContextMenu(const QPoint& globalPos, int iconIdx) {
    QMenu m(this);
    m.setStyleSheet(menuCss(!prefs_ || prefs_->darkMode));

    if (iconIdx >= 0) {
        const auto item = items_[iconIdx];
        connect(m.addAction("Open"), &QAction::triggered, this, [this, item]() {
            if (!item.appLaunch.isEmpty()) launchApp(item.appLaunch);
            else if (item.isDir) launchApp("finder", item.realPath);
            else openFile(item.realPath);
        });
        if (!item.realPath.isEmpty() && item.realPath != "/") {
            connect(m.addAction("Quick Look"), &QAction::triggered, this, [this, item]() { openQuickLook(item.realPath); });
        }
        if (item.isDir) {
            connect(m.addAction("Open Terminal Here"), &QAction::triggered, this, [this, item]() { launchApp("terminal", item.realPath); });
        }
        connect(m.addAction("Get Info"), &QAction::triggered, this, [this, item]() {
            openGetInfo(item.realPath.isEmpty() ? item.label : item.realPath);
        });

        if (!item.isVirtual) {
            m.addSeparator();
            connect(m.addAction("Cut"), &QAction::triggered, this, [this]() {
                clipboardPaths_.clear();
                for (const auto& it : items_) {
                    if (selectedIds_.contains(it.id) && !it.isVirtual) clipboardPaths_.append(it.realPath);
                }
                clipboardCut_ = true;
            });
            connect(m.addAction("Copy"), &QAction::triggered, this, [this]() {
                clipboardPaths_.clear();
                for (const auto& it : items_) {
                    if (selectedIds_.contains(it.id) && !it.isVirtual) clipboardPaths_.append(it.realPath);
                }
                clipboardCut_ = false;
            });
            connect(m.addAction("Duplicate"), &QAction::triggered, this, [this, item]() {
                QFileInfo fi(item.realPath);
                if (fi.isFile()) {
                    QString cp = fi.absolutePath() + "/" + fi.completeBaseName() + " copy" +
                                 (fi.suffix().isEmpty() ? "" : ("." + fi.suffix()));
                    QFile::copy(fi.absoluteFilePath(), cp);
                    reloadDesktopIcons();
                }
            });
            connect(m.addAction("Rename"), &QAction::triggered, this, [this, item]() {
                QFileInfo fi(item.realPath);
                bool ok = false;
                QString nn = QInputDialog::getText(this, "Rename", "New name:", QLineEdit::Normal, fi.fileName(), &ok);
                if (ok && !nn.trimmed().isEmpty() && nn.trimmed() != fi.fileName()) {
                    QString np = fi.absolutePath() + "/" + nn.trimmed();
                    if (QFile::rename(fi.absoluteFilePath(), np)) {
                        if (savedPositions_.contains(item.id)) {
                            savedPositions_.insert(np, savedPositions_.take(item.id));
                            DesktopMetadataStore::savePositions(savedPositions_);
                        }
                        reloadDesktopIcons();
                    }
                }
            });
            QMenu* tags = m.addMenu("Tags");
            for (const QString& tk : {"red", "orange", "yellow", "green", "blue", "purple"}) {
                connect(tags->addAction("●  " + tk.left(1).toUpper() + tk.mid(1)), &QAction::triggered, this, [this, item, tk]() {
                    QStringList list = tagsStore_.value(item.realPath);
                    if (list.contains(tk)) list.removeAll(tk);
                    else list.append(tk);
                    tagsStore_[item.realPath] = list;
                    DesktopMetadataStore::saveTags(tagsStore_);
                    update();
                });
            }
            m.addSeparator();
            connect(m.addAction("Move to Trash"), &QAction::triggered, this, [this]() {
                for (const auto& it : items_) {
                    if (selectedIds_.contains(it.id) && !it.isVirtual) {
                        TrashHelper::moveToTrash(it.realPath);
                    }
                }
                selectedIds_.clear();
                reloadDesktopIcons();
            });
        }
    } else {
        connect(m.addAction("New Folder"), &QAction::triggered, this, &DesktopSurface::createNewFolderOnDesktop);
        connect(m.addAction("New Text Document"), &QAction::triggered, this, &DesktopSurface::createNewFileOnDesktop);
        connect(m.addAction("Open Terminal Here"), &QAction::triggered, this, [this]() { launchApp("terminal", QDir::homePath() + "/Desktop"); });
        connect(m.addAction("Open Thunar (Files)"), &QAction::triggered, this, [this]() { launchApp("finder", QDir::homePath() + "/Desktop"); });
        if (!clipboardPaths_.isEmpty()) {
            connect(m.addAction("Paste"), &QAction::triggered, this, &DesktopSurface::pasteClipboardToDesktop);
        }
        m.addSeparator();
        QMenu* sortMenu = m.addMenu("Sort Desktop Icons");
        connect(sortMenu->addAction("By Name"), &QAction::triggered, this, [this]() { sortDesktopIcons("name"); });
        connect(sortMenu->addAction("By Type"), &QAction::triggered, this, [this]() { sortDesktopIcons("type"); });
        connect(sortMenu->addAction("By Date Modified"), &QAction::triggered, this, [this]() { sortDesktopIcons("modified"); });
        connect(sortMenu->addAction("Align to Clean Grid"), &QAction::triggered, this, [this]() { sortDesktopIcons("grid"); });
        connect(m.addAction("Refresh Desktop"), &QAction::triggered, this, &DesktopSurface::reloadDesktopIcons);
        m.addSeparator();
        connect(m.addAction("Change Wallpaper..."), &QAction::triggered, this, [this]() { launchApp("settings", "wallpaper"); });
        connect(m.addAction("Customize Glass, Dock & Bar..."), &QAction::triggered, this, [this]() { launchApp("settings", "customize"); });
        connect(m.addAction(prefs_->showGlassPill ? "Hide Regular Glass Pill" : "Show Regular Glass Pill"), &QAction::triggered, this, [this]() {
            prefs_->showGlassPill = !prefs_->showGlassPill;
            prefs_->save();
            applyCustomization();
        });
        connect(m.addAction("Lock Screen"), &QAction::triggered, this, &DesktopSurface::activateLockScreen);
    }
    m.exec(globalPos);
}

void DesktopSurface::createNewFolderOnDesktop() {
    bool ok = false;
    QString name = QInputDialog::getText(this, "New Folder", "Folder name:", QLineEdit::Normal, "New Folder", &ok);
    if (ok && !name.trimmed().isEmpty()) {
        QDir(QDir::homePath() + "/Desktop").mkdir(name.trimmed());
        reloadDesktopIcons();
    }
}

void DesktopSurface::createNewFileOnDesktop() {
    bool ok = false;
    QString name = QInputDialog::getText(this, "New Document", "File name:", QLineEdit::Normal, "Untitled.txt", &ok);
    if (ok && !name.trimmed().isEmpty()) {
        QString p = QDir::homePath() + "/Desktop/" + name.trimmed();
        QFile f(p);
        if (f.open(QIODevice::WriteOnly | QIODevice::Text)) {
            f.write("");
        }
        reloadDesktopIcons();
    }
}

void DesktopSurface::pasteClipboardToDesktop() {
    QString destDir = QDir::homePath() + "/Desktop";
    for (const QString& src : clipboardPaths_) {
        QFileInfo fi(src);
        if (!fi.exists()) continue;
        QString dst = destDir + "/" + fi.fileName();
        if (QFileInfo::exists(dst)) {
            dst = destDir + "/" + fi.completeBaseName() + "_copy" + (fi.suffix().isEmpty() ? "" : ("." + fi.suffix()));
        }
        if (clipboardCut_) QFile::rename(src, dst);
        else if (fi.isFile()) QFile::copy(src, dst);
    }
    if (clipboardCut_) clipboardPaths_.clear();
    reloadDesktopIcons();
}

void DesktopSurface::refreshTrashCount() {
    reloadDesktopIcons();
}

void DesktopSurface::focusWindow(GlassWindow* win) {
    if (!win) return;
    for (auto* w : windows_) {
        w->setFocusedWindow(w == win);
    }
    win->raise();
    updateTopBarForActiveWindow();
}

void DesktopSurface::updateTopBarForActiveWindow() {
    if (!topBar_) return;
    for (int i = windows_.size() - 1; i >= 0; --i) {
        if (windows_[i]->isVisible() && !windows_[i]->isMinimizedToDock() && windows_[i]->isFocusedWindow()) {
            topBar_->setActiveApp(windows_[i]->appKey(), windows_[i]->title());
            return;
        }
    }
    topBar_->setActiveApp("finder", "Thunar");
}

void DesktopSurface::launchApp(const QString& appKey, const QString& arg) {
    if (appKey == "launchpad") { toggleLaunchpad(); return; }

    if (appKey == "safari") {
        // Real Linux browser (Firefox ESR or Chromium)
        if (!QProcess::startDetached("firefox-esr", {})) {
            if (!QProcess::startDetached("firefox", {})) {
                if (!QProcess::startDetached("chromium", {"--no-first-run"})) {
                    QProcess::startDetached("x-www-browser", {});
                }
            }
        }
        return;
    }

    // Reuse existing window for single-instance apps if requested without specific path/arg
    if (appKey == "settings" || appKey == "liquidglass" || appKey == "calculator" || appKey == "trash") {
        for (auto* w : windows_) {
            if (w->appKey() == appKey) {
                w->setMinimizedToDock(false);
                focusWindow(w);
                if (appKey == "settings" && !arg.isEmpty()) {
                    if (auto* sa = qobject_cast<SettingsApp*>(w->contentWidget())) sa->selectSection(arg);
                }
                return;
            }
        }
    }

    AppMetaInfo meta = appMetaForKey(appKey);
    QString title = meta.label;
    if (appKey == "terminal") title = "Terminal — bash";

    QString instId = QString("win-%1").arg(++windowCounter_);
    auto sceneFn = [this]() -> const QImage& {
        return wp_->renderToScene(size(), prefs_->wallpaper, prefs_->customWallpaperPath);
    };

    auto* gw = new GlassWindow(instId, appKey, title, meta.minW, meta.minH, prefs_, sceneFn, this);
    QWidget* content = nullptr;

    if (appKey == "finder" || appKey == "trash") {
        QString start = (appKey == "trash") ? TrashHelper::filesDir() : (arg.isEmpty() ? QDir::homePath() + "/Desktop" : arg);
        auto* fa = new FilesApp(
            start,
            prefs_,
            &tagsStore_,
            [this](const QString& p) {
                if (p.startsWith("app://")) launchApp(p.mid(6));
                else openFile(p);
            },
            [this](const QString& dir) { launchApp("terminal", dir); },
            [this](const QString& p) { openQuickLook(p); },
            [this](const QString& p) { openGetInfo(p); },
            [this]() { refreshTrashCount(); },
            gw
        );
        if (appKey == "trash") fa->showTrash();
        content = fa;
    } else if (appKey == "liquidglass") {
        content = new LiquidGlassStudioApp(prefs_, wp_, [this]() { applyCustomization(); }, gw);
    } else if (appKey == "terminal") {
        content = new TerminalApp(arg, gw);
    } else if (appKey == "notes") {
        content = new NotesApp(arg, gw);
    } else if (appKey == "calculator") {
        content = new CalculatorApp(gw);
    } else if (appKey == "photos" || appKey == "preview") {
        content = new PhotosApp(arg, prefs_, wp_, [this]() { applyCustomization(); }, gw);
    } else if (appKey == "music") {
        content = new MusicApp(gw);
    } else if (appKey == "messages") {
        content = new MessagesApp(gw);
    } else if (appKey == "mail") {
        content = new MailApp(gw);
    } else if (appKey == "settings") {
        content = new SettingsApp(
            arg,
            reader_,
            prefs_,
            wp_,
            [this]() { applyCustomization(); },
            [this]() { activateLockScreen(); },
            gw
        );
    }

    if (content) gw->setContentWidget(content);

    QRect safe = safeWindowArea();
    int w = qMin(meta.defaultW, qMax(meta.minW, safe.width() - 20));
    int h = qMin(meta.defaultH, qMax(meta.minH, safe.height() - 20));
    int cascade = (windows_.size() % 6) * 24;
    int x = qBound(safe.left(), safe.left() + (safe.width() - w) / 2 + cascade - 40, qMax(safe.left(), safe.right() - w));
    int y = qBound(safe.top(), safe.top() + (safe.height() - h) / 2 + cascade - 20, qMax(safe.top(), safe.bottom() - h));
    gw->setGeometry(x, y, w, h);
    gw->updateDesktopBounds(safe);

    connect(gw, &GlassWindow::focusRequested, this, &DesktopSurface::focusWindow);
    connect(gw, &GlassWindow::minimizeRequested, this, [this](GlassWindow* wPtr) {
        wPtr->setMinimizedToDock(true);
        updateDockMagnification();
        updateTopBarForActiveWindow();
        update();
    });
    connect(gw, &GlassWindow::closeRequested, this, [this](GlassWindow* wPtr) {
        windows_.removeAll(wPtr);
        wPtr->deleteLater();
        updateDockMagnification();
        updateTopBarForActiveWindow();
        update();
    });

    windows_.append(gw);
    gw->show();
    focusWindow(gw);
    updateDockMagnification();
    update();
}

void DesktopSurface::openFile(const QString& path) {
    QString kind = Icons::fileKindForPath(path);
    if (QFileInfo(path).isDir()) {
        launchApp("finder", path);
    } else if (kind == "image") {
        launchApp("preview", path);
    } else {
        launchApp("notes", path);
    }
}

void DesktopSurface::openQuickLook(const QString& path) {
    QDialog dlg(this);
    dlg.setWindowTitle("Quick Look — " + QFileInfo(path).fileName());
    dlg.resize(560, 400);
    dlg.setStyleSheet(QString("background: %1; color: %2;")
        .arg(prefs_->darkMode ? "#18181B" : "#FAFAFA", prefs_->darkMode ? "#F4F4F5" : "#18181B"));
    auto* lay = new QVBoxLayout(&dlg);
    QString kind = Icons::fileKindForPath(path);
    if (kind == "image") {
        auto* lbl = new QLabel(&dlg);
        lbl->setAlignment(Qt::AlignCenter);
        lbl->setPixmap(QPixmap(path).scaled(520, 340, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        lay->addWidget(lbl, 1);
    } else if (QFileInfo(path).isDir()) {
        auto* lbl = new QLabel(QString("Folder: %1\n%2 items").arg(path).arg(QDir(path).entryList(QDir::NoDotAndDotDot | QDir::AllEntries).size()), &dlg);
        lbl->setAlignment(Qt::AlignCenter);
        lay->addWidget(lbl, 1);
    } else {
        auto* txt = new QPlainTextEdit(&dlg);
        txt->setReadOnly(true);
        QFile f(path);
        if (f.open(QIODevice::ReadOnly)) txt->setPlainText(QString::fromUtf8(f.read(65536)));
        txt->setStyleSheet("font-family: 'JetBrains Mono', monospace; font-size: 12px;");
        lay->addWidget(txt, 1);
    }
    dlg.exec();
}

void DesktopSurface::openGetInfo(const QString& path) {
    QFileInfo fi(path);
    QDialog dlg(this);
    dlg.setWindowTitle((fi.exists() ? fi.fileName() : path) + " Info");
    dlg.resize(360, 290);
    dlg.setStyleSheet(QString("background: %1; color: %2; font-family: 'Inter', sans-serif; font-size: 12px;")
        .arg(prefs_->darkMode ? "#18181B" : "#FFFFFF", prefs_->darkMode ? "#F4F4F5" : "#18181B"));
    auto* lay = new QVBoxLayout(&dlg);
    auto* hdr = new QHBoxLayout();
    auto* ico = new QLabel(&dlg);
    ico->setPixmap(fi.exists() ? Icons::filePixmap(Icons::fileKindForPath(path), 48) : Icons::appPixmap("liquidglass", 48));
    auto* title = new QLabel(fi.exists() ? fi.fileName() : path, &dlg);
    title->setStyleSheet("font-weight: 700; font-size: 15px;");
    hdr->addWidget(ico);
    hdr->addSpacing(10);
    hdr->addWidget(title, 1);
    lay->addLayout(hdr);
    lay->addWidget(new QLabel("Path: " + (fi.exists() ? fi.absoluteFilePath() : path), &dlg));
    if (fi.exists()) {
        lay->addWidget(new QLabel("Kind: " + (fi.isDir() ? "Folder" : Icons::fileKindForPath(path).toUpper()), &dlg));
        lay->addWidget(new QLabel("Size: " + QLocale().formattedDataSize(fi.size()), &dlg));
        lay->addWidget(new QLabel("Modified: " + fi.lastModified().toString("MMM d, yyyy hh:mm"), &dlg));
    }
    lay->addStretch();
    dlg.exec();
}

void DesktopSurface::showAbout() {
    launchApp("settings", "about");
}

void DesktopSurface::toggleLaunchpad() {
    if (launchpadOverlay_) {
        launchpadOverlay_->deleteLater();
        launchpadOverlay_ = nullptr;
        return;
    }
    auto* ov = new QWidget(this);
    ov->setGeometry(rect());
    ov->setStyleSheet("background: rgba(8, 10, 14, 0.72);");
    auto* lay = new QVBoxLayout(ov);
    lay->setContentsMargins(60, 64, 60, 80);
    lay->setSpacing(28);

    auto* search = new QLineEdit(ov);
    search->setPlaceholderText("Search Applications");
    search->setFixedWidth(280);
    search->setStyleSheet("background: rgba(255,255,255,0.14); color: white; border: 1px solid rgba(255,255,255,0.24); border-radius: 11px; padding: 8px 14px; font-size: 13px;");
    lay->addWidget(search, 0, Qt::AlignHCenter);

    auto* gridHost = new QWidget(ov);
    gridHost->setStyleSheet("background: transparent;");
    auto* grid = new QGridLayout(gridHost);
    grid->setHorizontalSpacing(38);
    grid->setVerticalSpacing(26);

    auto populate = [this, grid, gridHost](const QString& q) {
        while (auto* item = grid->takeAt(0)) {
            if (item->widget()) item->widget()->deleteLater();
            delete item;
        }
        int col = 0, row = 0;
        for (const auto& meta : allAppsMeta()) {
            if (meta.id == AppId::Launchpad || meta.id == AppId::Trash) continue;
            if (!q.isEmpty() && !meta.label.toLower().contains(q.toLower())) continue;
            auto* cell = new QPushButton(gridHost);
            cell->setFixedSize(108, 106);
            cell->setCursor(Qt::PointingHandCursor);
            cell->setStyleSheet("QPushButton { background: transparent; border: none; color: white; font-size: 12px; font-weight: 500; } QPushButton:hover { background: rgba(255,255,255,0.10); border-radius: 14px; }");
            auto* v = new QVBoxLayout(cell);
            auto* ic = new QLabel(cell);
            ic->setPixmap(Icons::appPixmap(meta.key, 66));
            ic->setAlignment(Qt::AlignCenter);
            auto* lb = new QLabel(meta.label, cell);
            lb->setAlignment(Qt::AlignCenter);
            lb->setStyleSheet("color: white; font-size: 11px; font-weight: 500;");
            v->addWidget(ic);
            v->addWidget(lb);
            connect(cell, &QPushButton::clicked, this, [this, k = meta.key]() {
                toggleLaunchpad();
                launchApp(k);
            });
            grid->addWidget(cell, row, col);
            if (++col >= 6) { col = 0; ++row; }
        }
    };
    populate("");
    connect(search, &QLineEdit::textChanged, this, populate);

    auto* closeBtn = new QPushButton("Close Applications (Esc)", ov);
    closeBtn->setStyleSheet("background: rgba(255,255,255,0.14); color: white; border: 1px solid rgba(255,255,255,0.2); border-radius: 10px; padding: 6px 16px;");
    connect(closeBtn, &QPushButton::clicked, this, &DesktopSurface::toggleLaunchpad);

    lay->addWidget(gridHost, 0, Qt::AlignHCenter);
    lay->addStretch();
    lay->addWidget(closeBtn, 0, Qt::AlignHCenter);

    ov->show();
    ov->raise();
    search->setFocus();
    launchpadOverlay_ = ov;
}

void DesktopSurface::toggleSpotlight() {
    if (spotlightOverlay_) {
        spotlightOverlay_->deleteLater();
        spotlightOverlay_ = nullptr;
        return;
    }
    auto* ov = new QWidget(this);
    ov->setGeometry(rect());
    ov->setStyleSheet("background: rgba(0, 0, 0, 0.35);");
    auto* lay = new QVBoxLayout(ov);
    lay->setContentsMargins(0, height() / 6, 0, 0);

    auto* box = new QWidget(ov);
    box->setFixedWidth(560);
    box->setStyleSheet("background: rgba(24, 24, 28, 0.94); border: 1px solid rgba(255,255,255,0.22); border-radius: 18px;");
    auto* bLay = new QVBoxLayout(box);
    bLay->setContentsMargins(14, 12, 14, 12);
    auto* input = new QLineEdit(box);
    input->setPlaceholderText("Search Applications & Linux Files...");
    input->setStyleSheet("background: transparent; color: white; border: none; border-bottom: 1px solid rgba(255,255,255,0.12); padding: 8px 4px; font-size: 16px;");
    auto* resList = new QListWidget(box);
    resList->setFixedHeight(250);
    resList->setStyleSheet("background: transparent; color: white; border: none; font-size: 13px;");
    auto* closeB = new QPushButton("Close", box);
    closeB->setStyleSheet("background: rgba(255,255,255,0.10); color: white; border: none; border-radius: 8px; padding: 5px 12px;");
    bLay->addWidget(input);
    bLay->addWidget(resList);
    bLay->addWidget(closeB, 0, Qt::AlignRight);
    lay->addWidget(box, 0, Qt::AlignHCenter | Qt::AlignTop);
    lay->addStretch();

    auto updateSearch = [resList](const QString& text) {
        resList->clear();
        QString q = text.trimmed().toLower();
        for (const auto& m : allAppsMeta()) {
            if (m.id == AppId::Trash) continue;
            if (q.isEmpty() || m.label.toLower().contains(q)) {
                auto* it = new QListWidgetItem(Icons::appIcon(m.key, 22), "App: " + m.label);
                it->setData(Qt::UserRole, "app://" + m.key);
                resList->addItem(it);
            }
        }
        if (!q.isEmpty()) {
            for (const QString& sub : {QDir::homePath() + "/Desktop", QDir::homePath() + "/Documents"}) {
                QDir d(sub);
                for (const QFileInfo& fi : d.entryInfoList(QDir::NoDotAndDotDot | QDir::AllEntries)) {
                    if (fi.fileName().toLower().contains(q)) {
                        auto* it = new QListWidgetItem(QIcon(Icons::filePixmap(Icons::fileKindForPath(fi.absoluteFilePath()), 22)), fi.fileName() + " — " + sub);
                        it->setData(Qt::UserRole, fi.absoluteFilePath());
                        resList->addItem(it);
                    }
                }
            }
        }
    };
    updateSearch("");
    connect(input, &QLineEdit::textChanged, this, updateSearch);
    connect(resList, &QListWidget::itemClicked, this, [this](QListWidgetItem* it) {
        QString d = it->data(Qt::UserRole).toString();
        toggleSpotlight();
        if (d.startsWith("app://")) launchApp(d.mid(6));
        else openFile(d);
    });
    connect(closeB, &QPushButton::clicked, this, &DesktopSurface::toggleSpotlight);

    ov->show();
    ov->raise();
    input->setFocus();
    spotlightOverlay_ = ov;
}

void DesktopSurface::toggleControlCenter() {
    if (controlCenterPopup_) {
        controlCenterPopup_->deleteLater();
        controlCenterPopup_ = nullptr;
        return;
    }
    auto* cc = new QWidget(this);
    cc->setGeometry(qMax(12, width() - 320), (prefs_ ? prefs_->topBarHeight : 28) + 8, 304, 340);
    cc->setStyleSheet("background: rgba(24, 24, 28, 0.94); border: 1px solid rgba(255,255,255,0.22); border-radius: 18px; color: white; font-family: 'Inter', sans-serif; font-size: 12px;");
    auto* lay = new QVBoxLayout(cc);
    lay->setContentsMargins(16, 16, 16, 16);
    lay->setSpacing(10);

    auto* hdr = new QLabel("Control Center", cc);
    hdr->setStyleSheet("font-weight: 700; font-size: 14px; border: none;");
    lay->addWidget(hdr);

    auto* row1 = new QHBoxLayout();
    auto* darkBtn = new QPushButton(prefs_->darkMode ? "Theme: Dark" : "Theme: Light", cc);
    auto* pillBtn = new QPushButton(prefs_->showGlassPill ? "Glass Pill: ON" : "Glass Pill: OFF", cc);
    for (auto* b : {darkBtn, pillBtn}) b->setStyleSheet("QPushButton { background: rgba(255,255,255,0.12); color: white; border: none; border-radius: 10px; padding: 8px; }");
    row1->addWidget(darkBtn);
    row1->addWidget(pillBtn);
    lay->addLayout(row1);

    auto* gLbl = new QLabel("Liquid Glass Preset", cc);
    gLbl->setStyleSheet("color: #A1A1AA; font-size: 11px; border: none;");
    lay->addWidget(gLbl);
    auto* prRow = new QHBoxLayout();
    for (const auto& gp : {GlassParams::regular(), GlassParams::clear(), GlassParams::frosted()}) {
        auto* b = new QPushButton(gp.preset.left(1).toUpper() + gp.preset.mid(1), cc);
        b->setStyleSheet("QPushButton { background: rgba(59,130,246,0.28); color: white; border: none; border-radius: 8px; padding: 6px; }");
        connect(b, &QPushButton::clicked, this, [this, gp]() {
            prefs_->glass = gp;
            prefs_->save();
            applyCustomization();
        });
        prRow->addWidget(b);
    }
    lay->addLayout(prRow);

    auto* volLbl = new QLabel("Sound Volume", cc);
    volLbl->setStyleSheet("color: #A1A1AA; font-size: 11px; border: none;");
    auto* volSl = new QSlider(Qt::Horizontal, cc);
    volSl->setRange(0, 100);
    volSl->setValue(75);
    connect(volSl, &QSlider::valueChanged, this, [](int v) {
        QProcess::startDetached("amixer", {"sset", "Master", QString("%1%").arg(v)});
    });
    lay->addWidget(volLbl);
    lay->addWidget(volSl);

    auto* row2 = new QHBoxLayout();
    auto* setBtn = new QPushButton("Settings...", cc);
    auto* lockBtn = new QPushButton("Lock Screen", cc);
    auto* closeBtn = new QPushButton("Close", cc);
    for (auto* b : {setBtn, lockBtn, closeBtn}) b->setStyleSheet("QPushButton { background: rgba(255,255,255,0.12); color: white; border: none; border-radius: 8px; padding: 6px 10px; }");
    row2->addWidget(setBtn);
    row2->addWidget(lockBtn);
    row2->addWidget(closeBtn);
    lay->addStretch();
    lay->addLayout(row2);

    connect(darkBtn, &QPushButton::clicked, this, [this, darkBtn]() {
        prefs_->darkMode = !prefs_->darkMode;
        prefs_->save();
        darkBtn->setText(prefs_->darkMode ? "Theme: Dark" : "Theme: Light");
        applyCustomization();
    });
    connect(pillBtn, &QPushButton::clicked, this, [this, pillBtn]() {
        prefs_->showGlassPill = !prefs_->showGlassPill;
        prefs_->save();
        pillBtn->setText(prefs_->showGlassPill ? "Glass Pill: ON" : "Glass Pill: OFF");
        applyCustomization();
    });
    connect(setBtn, &QPushButton::clicked, this, [this]() { toggleControlCenter(); launchApp("settings", "customize"); });
    connect(lockBtn, &QPushButton::clicked, this, [this]() { toggleControlCenter(); activateLockScreen(); });
    connect(closeBtn, &QPushButton::clicked, this, &DesktopSurface::toggleControlCenter);

    cc->show();
    cc->raise();
    controlCenterPopup_ = cc;
}

void DesktopSurface::activateLockScreen() {
    if (lockScreenOverlay_) return;
    auto* ls = new QWidget(this);
    ls->setGeometry(rect());
    ls->setStyleSheet("background: rgba(5, 6, 10, 0.88); color: white; font-family: 'Inter', sans-serif;");
    auto* lay = new QVBoxLayout(ls);
    lay->setAlignment(Qt::AlignCenter);

    auto* dateLbl = new QLabel(QDateTime::currentDateTime().toString("dddd, MMM d"), ls);
    dateLbl->setAlignment(Qt::AlignCenter);
    dateLbl->setStyleSheet("font-size: 16px; color: rgba(255,255,255,0.65);");

    auto* timeLbl = new QLabel(QDateTime::currentDateTime().toString("HH:mm"), ls);
    timeLbl->setAlignment(Qt::AlignCenter);
    timeLbl->setStyleSheet("font-size: 76px; font-weight: 700; color: white;");

    auto* unlockBtn = new QPushButton("Click to Unlock Chapri OS", ls);
    unlockBtn->setCursor(Qt::PointingHandCursor);
    unlockBtn->setStyleSheet("QPushButton { background: rgba(255,255,255,0.16); color: white; border: 1px solid rgba(255,255,255,0.28); border-radius: 18px; padding: 10px 24px; font-size: 13px; } QPushButton:hover { background: rgba(59,130,246,0.75); }");

    lay->addWidget(dateLbl);
    lay->addWidget(timeLbl);
    lay->addSpacing(32);
    lay->addWidget(unlockBtn, 0, Qt::AlignCenter);

    connect(unlockBtn, &QPushButton::clicked, this, [this]() {
        if (lockScreenOverlay_) {
            lockScreenOverlay_->deleteLater();
            lockScreenOverlay_ = nullptr;
        }
    });

    ls->show();
    ls->raise();
    lockScreenOverlay_ = ls;
}

} // namespace chapri
