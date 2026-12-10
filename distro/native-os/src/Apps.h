#pragma once

#include "SysInfo.h"
#include "Theme.h"

#include <QFileSystemModel>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QSocketNotifier>
#include <QTableWidget>
#include <QTimer>
#include <QTreeView>

#include <functional>

namespace chapri {

class FilesWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit FilesWindow(
        std::function<void(const QString&)> openInEditor,
        std::function<void(const QString&)> openTerminalAt,
        QWidget* parent = nullptr
    );
    void navigateTo(const QString& path);

private:
    QFileSystemModel* model_ = nullptr;
    QTreeView* tree_ = nullptr;
    QLineEdit* pathEdit_ = nullptr;
    std::function<void(const QString&)> openInEditor_;
    std::function<void(const QString&)> openTerminalAt_;
};

class TerminalWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit TerminalWindow(const QString& startDir = QString(), QWidget* parent = nullptr);
    ~TerminalWindow() override;

private slots:
    void onPtyReadable();
    void sendInputLine();

private:
    void startShell(const QString& startDir);
    void appendCleanOutput(const QByteArray& raw);

    QPlainTextEdit* output_ = nullptr;
    QLineEdit* input_ = nullptr;
    QSocketNotifier* notifier_ = nullptr;
    int masterFd_ = -1;
    int childPid_ = -1;
};

class EditorWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit EditorWindow(const QString& filePath = QString(), QWidget* parent = nullptr);
    void loadFile(const QString& path);

private:
    void saveFile();

    QPlainTextEdit* editor_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    QString currentPath_;
};

class MonitorWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MonitorWindow(SysInfoReader* reader, QWidget* parent = nullptr);

private slots:
    void refresh();

private:
    SysInfoReader* reader_ = nullptr;
    QProgressBar* cpuBar_ = nullptr;
    QProgressBar* memBar_ = nullptr;
    QLabel* cpuValue_ = nullptr;
    QLabel* memValue_ = nullptr;
    QLabel* metaValue_ = nullptr;
    QTableWidget* table_ = nullptr;
    QTimer* timer_ = nullptr;
};

class SoftwareWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit SoftwareWindow(QWidget* parent = nullptr);

private:
    void loadInstalledPackages();
    void runAptSearch();
    void installPackage(const QString& pkgName);

    QLineEdit* searchEdit_ = nullptr;
    QTableWidget* table_ = nullptr;
    QLabel* statusLabel_ = nullptr;
};

class DriversWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit DriversWindow(SysInfoReader* reader, QWidget* parent = nullptr);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void reloadHardwareTabs();

    SysInfoReader* reader_ = nullptr;
    QWidget* inputPad_ = nullptr;
    QLabel* mouseReadout_ = nullptr;
    QLabel* keyReadout_ = nullptr;
    QPlainTextEdit* lsmodView_ = nullptr;
    QPlainTextEdit* xinputView_ = nullptr;
    QPlainTextEdit* pciView_ = nullptr;
};

class SettingsWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit SettingsWindow(
        SysInfoReader* reader,
        WallpaperMode currentWallpaper,
        AccentTone currentAccent,
        std::function<void(WallpaperMode)> onWallpaperChanged,
        std::function<void(AccentTone)> onAccentChanged,
        QWidget* parent = nullptr
    );
};

} // namespace chapri
