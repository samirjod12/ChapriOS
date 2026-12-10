#include "Apps.h"
#include "ShellPanels.h"
#include "SysInfo.h"
#include "Theme.h"

#include <QApplication>
#include <QDir>
#include <QProcess>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("chapri-shell");
    app.setOrganizationName("Chapri OS");
    app.setQuitOnLastWindowClosed(false);

    chapri::AccentTone currentAccent = chapri::AccentTone::Platinum;
    chapri::WallpaperMode currentWallpaper = chapri::WallpaperMode::ObsidianMatte;
    app.setStyleSheet(chapri::buildAppStyleSheet(currentAccent));

    chapri::SysInfoReader sysReader;

    chapri::DesktopSurface* desktop = nullptr;
    chapri::StartMenuPopup* startMenu = nullptr;
    chapri::ControlCenterPopup* controlCenter = nullptr;
    chapri::LockScreenOverlay* lockScreen = nullptr;

    chapri::ShellCallbacks callbacks;

    callbacks.setWallpaper = [&](chapri::WallpaperMode mode) {
        currentWallpaper = mode;
        if (desktop) desktop->setWallpaper(mode);
    };

    callbacks.setAccent = [&](chapri::AccentTone tone) {
        currentAccent = tone;
        app.setStyleSheet(chapri::buildAppStyleSheet(tone));
        if (desktop) desktop->setAccent(tone);
    };

    callbacks.lockScreen = [&]() {
        if (lockScreen) lockScreen->activate();
    };

    callbacks.toggleStartMenu = [&]() {
        if (!startMenu) return;
        if (startMenu->isVisible()) startMenu->hide();
        else startMenu->popupAtBottomLeft();
    };

    callbacks.toggleControlCenter = [&]() {
        if (!controlCenter) return;
        if (controlCenter->isVisible()) controlCenter->hide();
        else controlCenter->popupAtTopRight();
    };

    std::function<void(const QString&)> openInEditor = [&](const QString& filePath) {
        auto* win = new chapri::EditorWindow(filePath);
        win->setAttribute(Qt::WA_DeleteOnClose);
        win->show();
    };

    std::function<void(const QString&)> openTerminalAt = [&](const QString& dirPath) {
        auto* win = new chapri::TerminalWindow(dirPath);
        win->setAttribute(Qt::WA_DeleteOnClose);
        win->show();
    };

    callbacks.launchApp = [&](chapri::AppId id, const QString& arg) {
        switch (id) {
            case chapri::AppId::Files: {
                auto* win = new chapri::FilesWindow(openInEditor, openTerminalAt);
                if (!arg.isEmpty()) win->navigateTo(arg);
                win->setAttribute(Qt::WA_DeleteOnClose);
                win->show();
                break;
            }
            case chapri::AppId::Terminal: {
                openTerminalAt(arg);
                break;
            }
            case chapri::AppId::Editor: {
                openInEditor(arg);
                break;
            }
            case chapri::AppId::Monitor: {
                auto* win = new chapri::MonitorWindow(&sysReader);
                win->setAttribute(Qt::WA_DeleteOnClose);
                win->show();
                break;
            }
            case chapri::AppId::Software: {
                auto* win = new chapri::SoftwareWindow();
                win->setAttribute(Qt::WA_DeleteOnClose);
                win->show();
                break;
            }
            case chapri::AppId::Drivers: {
                auto* win = new chapri::DriversWindow(&sysReader);
                win->setAttribute(Qt::WA_DeleteOnClose);
                win->show();
                break;
            }
            case chapri::AppId::Browser: {
                if (!QProcess::startDetached("chromium", {"--no-first-run"})) {
                    QProcess::startDetached("x-www-browser", {});
                }
                break;
            }
            case chapri::AppId::Installer: {
                QProcess::startDetached("sh", {"-c", "sudo calamares || calamares"});
                break;
            }
            case chapri::AppId::Settings: {
                auto* win = new chapri::SettingsWindow(
                    &sysReader,
                    currentWallpaper,
                    currentAccent,
                    callbacks.setWallpaper,
                    callbacks.setAccent
                );
                win->setAttribute(Qt::WA_DeleteOnClose);
                win->show();
                break;
            }
        }
    };

    desktop = new chapri::DesktopSurface(callbacks);
    auto* topBar = new chapri::TopBar(&sysReader, callbacks);
    auto* dockBar = new chapri::DockBar(callbacks);
    startMenu = new chapri::StartMenuPopup(callbacks);
    controlCenter = new chapri::ControlCenterPopup(callbacks);
    lockScreen = new chapri::LockScreenOverlay();

    desktop->show();
    topBar->show();
    dockBar->show();

    return app.exec();
}
