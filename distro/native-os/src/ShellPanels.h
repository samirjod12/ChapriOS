#pragma once

#include "DesktopState.h"
#include "GlassWindow.h"
#include "SysInfo.h"
#include "WallpaperRenderer.h"

#include <QFileSystemWatcher>
#include <QHash>
#include <QLabel>
#include <QLineEdit>
#include <QPoint>
#include <QPushButton>
#include <QRect>
#include <QSet>
#include <QTimer>
#include <QWidget>

namespace chapri {

struct DesktopItem {
    QString id;          // "virtual://root", "virtual://liquidglass", or absolute path
    QString label;
    QString iconKind;    // "disk", "app:liquidglass", or fileKind
    QString badge;
    QString realPath;
    QString appLaunch;
    bool isVirtual = false;
    bool isDir = false;
    QPoint pos;
};

class TopBar : public QWidget {
    Q_OBJECT
public:
    explicit TopBar(
        SysInfoReader* reader,
        DesktopCustomization* prefs,
        WallpaperRenderer* wp,
        ShellCallbacks cb,
        QWidget* parent = nullptr
    );

    void setActiveApp(const QString& appKey, const QString& appTitle);
    void refreshAppearance();

protected:
    void paintEvent(QPaintEvent* event) override;
    void showEvent(QShowEvent* event) override;

private slots:
    void updateClockAndStats();

private:
    void rebuildBarStyle();

    SysInfoReader* reader_ = nullptr;
    DesktopCustomization* prefs_ = nullptr;
    WallpaperRenderer* wp_ = nullptr;
    ShellCallbacks cb_;

    QString activeAppKey_ = "finder";
    QString activeAppTitle_ = "Chapri Files";

    QPushButton* chapriBtn_ = nullptr;
    QLabel* activeIconLbl_ = nullptr;
    QLabel* activeTitleLbl_ = nullptr;
    QList<QPushButton*> menuBtns_;
    QPushButton* restartBtn_ = nullptr;
    QPushButton* searchBtn_ = nullptr;
    QPushButton* wifiBtn_ = nullptr;
    QPushButton* soundBtn_ = nullptr;
    QPushButton* ccBtn_ = nullptr;
    QLabel* batteryLbl_ = nullptr;
    QLabel* dateTimeLbl_ = nullptr;
    QTimer* timer_ = nullptr;
    QImage barGlassCache_;
    QString lastBarSig_;
};

class DesktopSurface : public QWidget {
    Q_OBJECT
public:
    explicit DesktopSurface(
        SysInfoReader* reader,
        DesktopCustomization* prefs,
        WallpaperRenderer* wp,
        TopBar* topBar,
        QWidget* parent = nullptr
    );

    void applyCustomization();
    void reloadDesktopIcons();
    void launchApp(const QString& appKey, const QString& arg = QString());
    void openFile(const QString& path);
    void openQuickLook(const QString& path);
    void openGetInfo(const QString& path);
    void showAbout();
    void toggleSpotlight();
    void toggleLaunchpad();
    void toggleControlCenter();
    void activateLockScreen();
    void restartShellEffects();
    void changeScreenResolution(const QString& mode);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    QRect safeWindowArea() const;
    QRect dockOuterRect() const;
    QRect currentClockRect() const;
    QRect iconRectAt(const DesktopItem& item) const;
    QPoint snapPointToGrid(const QPoint& rawPos, const QSet<QString>& excludeIds, const QSet<qint64>& extraOccupied = {}) const;
    int hitTestDesktopIcon(const QPoint& pt) const;
    int hitTestDockItem(const QPoint& pt) const;
    void updateDockMagnification();
    void layoutDesktopDefaults();
    void sortDesktopIcons(const QString& by);
    void focusWindow(GlassWindow* win);
    void updateTopBarForActiveWindow();
    void refreshTrashCount();
    void showDesktopContextMenu(const QPoint& globalPos, int iconIdx, bool onClock = false);
    void createNewFolderOnDesktop();
    void createNewFileOnDesktop();
    void pasteClipboardToDesktop();

    SysInfoReader* reader_ = nullptr;
    DesktopCustomization* prefs_ = nullptr;
    WallpaperRenderer* wp_ = nullptr;
    TopBar* topBar_ = nullptr;

    QHash<QString, QPoint> savedPositions_;
    QHash<QString, QStringList> tagsStore_;
    QList<DesktopItem> items_;
    QSet<QString> selectedIds_;
    QStringList clipboardPaths_;
    bool clipboardCut_ = false;

    QFileSystemWatcher* watcher_ = nullptr;
    QTimer* clockTimer_ = nullptr;
    QTimer* dockAnimTimer_ = nullptr;

    // Clock glass cache & dragging
    QImage clockCache_;
    QString lastClockTime_;
    QString lastClockSig_;
    bool draggingClock_ = false;
    QPoint clockDragOffset_;

    // Dock state
    struct DockSlot {
        QString key;
        QString label;
        bool isMinimizedWin = false;
        GlassWindow* winPtr = nullptr;
        bool isTrash = false;
        QRect baseRect;
        double scale = 1.0;
        double targetScale = 1.0;
    };
    QList<DockSlot> dockSlots_;
    int hoveredDockIdx_ = -1;
    QPoint dockMousePos_;
    bool dockHovered_ = false;
    bool trashDropHover_ = false;
    QImage dockGlassCache_;
    QString lastDockSig_;

    // Draggable desktop pill
    QPoint pillPos_;
    bool draggingPill_ = false;
    QPoint pillDragOffset_;
    QImage pillCache_;
    QString lastPillSig_;

    // Desktop mouse interaction (marquee + multi-icon drag)
    bool marqueeActive_ = false;
    QPoint marqueeOrigin_;
    QPoint marqueeCurrent_;
    bool draggingIcons_ = false;
    QPoint iconDragStart_;
    QHash<QString, QPoint> dragInitialPositions_;

    // Windows-style edge snap preview overlay
    QRect snapPreviewRect_;
    bool snapPreviewVisible_ = false;

    // Managed windows
    QList<GlassWindow*> windows_;
    int windowCounter_ = 0;

    // Built-in overlays (children of DesktopSurface)
    QWidget* launchpadOverlay_ = nullptr;
    QWidget* spotlightOverlay_ = nullptr;
    QWidget* controlCenterPopup_ = nullptr;
    QWidget* lockScreenOverlay_ = nullptr;
};

} // namespace chapri
