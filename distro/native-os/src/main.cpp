#include "DesktopState.h"
#include "ShellPanels.h"
#include "SysInfo.h"
#include "WallpaperRenderer.h"

#include <QApplication>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("chapri-shell");
    app.setOrganizationName("Chapri OS");
    app.setQuitOnLastWindowClosed(false);

    chapri::DesktopCustomization prefs = chapri::DesktopCustomization::load();
    chapri::SysInfoReader sysReader;
    chapri::WallpaperRenderer wallpaperRenderer;

    chapri::TopBar* topBar = nullptr;
    chapri::DesktopSurface* desktop = nullptr;

    chapri::ShellCallbacks cb;
    cb.launchApp = [&](const QString& key, const QString& arg) {
        if (desktop) desktop->launchApp(key, arg);
    };
    cb.openFile = [&](const QString& path) {
        if (desktop) desktop->openFile(path);
    };
    cb.quickLook = [&](const QString& path) {
        if (desktop) desktop->openQuickLook(path);
    };
    cb.getInfo = [&](const QString& path) {
        if (desktop) desktop->openGetInfo(path);
    };
    cb.toggleSpotlight = [&]() {
        if (desktop) desktop->toggleSpotlight();
    };
    cb.toggleLaunchpad = [&]() {
        if (desktop) desktop->toggleLaunchpad();
    };
    cb.toggleControlCenter = [&]() {
        if (desktop) desktop->toggleControlCenter();
    };
    cb.showAbout = [&]() {
        if (desktop) desktop->showAbout();
    };
    cb.lockScreen = [&]() {
        if (desktop) desktop->activateLockScreen();
    };
    cb.restartBarAndDesktop = [&]() {
        if (desktop) desktop->restartShellEffects();
    };
    cb.applyCustomization = [&]() {
        if (desktop) desktop->applyCustomization();
    };

    topBar = new chapri::TopBar(&sysReader, &prefs, &wallpaperRenderer, cb);
    desktop = new chapri::DesktopSurface(&sysReader, &prefs, &wallpaperRenderer, topBar);

    desktop->show();
    topBar->show();

    return app.exec();
}
