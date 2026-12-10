#pragma once

#include "SysInfo.h"
#include "Theme.h"

#include <QFileSystemWatcher>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPixmap>
#include <QPushButton>
#include <QTimer>
#include <QWidget>

#include <functional>

namespace chapri {

enum class AppId {
    Files,
    Terminal,
    Editor,
    Monitor,
    Software,
    Drivers,
    Browser,
    Installer,
    Settings
};

struct ShellCallbacks {
    std::function<void(AppId, const QString&)> launchApp;
    std::function<void()> toggleStartMenu;
    std::function<void()> toggleControlCenter;
    std::function<void()> lockScreen;
    std::function<void(WallpaperMode)> setWallpaper;
    std::function<void(AccentTone)> setAccent;
};

class DesktopSurface : public QWidget {
    Q_OBJECT
public:
    explicit DesktopSurface(ShellCallbacks cb, QWidget* parent = nullptr);
    void setWallpaper(WallpaperMode mode);
    void setAccent(AccentTone tone);
    void reloadDesktopIcons();

protected:
    void paintEvent(QPaintEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;
    void showEvent(QShowEvent* event) override;

private:
    ShellCallbacks cb_;
    WallpaperMode wallpaper_ = WallpaperMode::ObsidianMatte;
    AccentTone accent_ = AccentTone::Platinum;
    QPixmap circleLogo_;
    QListWidget* iconsList_ = nullptr;
    QFileSystemWatcher* watcher_ = nullptr;
};

class TopBar : public QWidget {
    Q_OBJECT
public:
    explicit TopBar(SysInfoReader* reader, ShellCallbacks cb, QWidget* parent = nullptr);

protected:
    void showEvent(QShowEvent* event) override;

private slots:
    void updateStatus();

private:
    SysInfoReader* reader_ = nullptr;
    ShellCallbacks cb_;
    QPushButton* statsBtn_ = nullptr;
    QLabel* clockLabel_ = nullptr;
    QTimer* timer_ = nullptr;
};

class DockBar : public QWidget {
    Q_OBJECT
public:
    explicit DockBar(ShellCallbacks cb, QWidget* parent = nullptr);

protected:
    void showEvent(QShowEvent* event) override;

private:
    ShellCallbacks cb_;
};

class StartMenuPopup : public QWidget {
    Q_OBJECT
public:
    explicit StartMenuPopup(ShellCallbacks cb, QWidget* parent = nullptr);
    void popupAtBottomLeft();

private:
    void rebuildGrid(const QString& filter);

    ShellCallbacks cb_;
    QLineEdit* search_ = nullptr;
    QWidget* gridContainer_ = nullptr;
};

class ControlCenterPopup : public QWidget {
    Q_OBJECT
public:
    explicit ControlCenterPopup(ShellCallbacks cb, QWidget* parent = nullptr);
    void popupAtTopRight();

private:
    ShellCallbacks cb_;
};

class LockScreenOverlay : public QWidget {
    Q_OBJECT
public:
    explicit LockScreenOverlay(QWidget* parent = nullptr);
    void activate();

protected:
    void keyPressEvent(QKeyEvent* event) override;

private:
    QLabel* timeLabel_ = nullptr;
    QLabel* dateLabel_ = nullptr;
    QTimer* timer_ = nullptr;
};

} // namespace chapri
