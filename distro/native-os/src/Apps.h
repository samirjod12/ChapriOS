#pragma once

#include "DesktopState.h"
#include "SysInfo.h"
#include "WallpaperRenderer.h"

#include <QCheckBox>
#include <QComboBox>
#include <QHash>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QSocketNotifier>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTimer>
#include <QWidget>

#include <functional>

namespace chapri {

class FilesApp : public QWidget {
    Q_OBJECT
public:
    explicit FilesApp(
        const QString& initialPath,
        const DesktopCustomization* prefs,
        QHash<QString, QStringList>* tagsStore,
        std::function<void(const QString&)> onOpenFile,
        std::function<void(const QString&)> onOpenTerminalAt,
        std::function<void(const QString&)> onQuickLook,
        std::function<void(const QString&)> onGetInfo,
        std::function<void()> onTrashChanged,
        QWidget* parent = nullptr
    );
    void navigateTo(const QString& path);
    void showTrash();
    void refresh();

protected:
    void keyPressEvent(QKeyEvent* event) override;

private:
    enum class ViewMode { Icons, List, Columns, Gallery };
    enum class SortKey { Name, Kind, Modified, Size };

    void reloadListing();
    void renderView();
    QString currentSelectedPath() const;
    void showContextMenuForPath(const QString& path, const QPoint& globalPos);

    const DesktopCustomization* prefs_ = nullptr;
    QHash<QString, QStringList>* tagsStore_ = nullptr;
    std::function<void(const QString&)> onOpenFile_;
    std::function<void(const QString&)> onOpenTerminalAt_;
    std::function<void(const QString&)> onQuickLook_;
    std::function<void(const QString&)> onGetInfo_;
    std::function<void()> onTrashChanged_;

    QString currentDir_;
    bool viewingRecents_ = false;
    bool viewingTrash_ = false;
    bool viewingApps_ = false;
    QString filterTag_;
    QStringList history_;
    int historyIndex_ = -1;
    ViewMode viewMode_ = ViewMode::Icons;
    SortKey sortKey_ = SortKey::Name;
    bool sortAsc_ = true;

    QList<QFileInfo> currentEntries_;
    QLineEdit* searchEdit_ = nullptr;
    QLabel* titleLabel_ = nullptr;
    QLabel* pathLabel_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    QPushButton* backBtn_ = nullptr;
    QPushButton* fwdBtn_ = nullptr;
    QPushButton* trashSidebarBtn_ = nullptr;
    QStackedWidget* viewStack_ = nullptr;
    QListWidget* iconList_ = nullptr;
    QTableWidget* tableList_ = nullptr;
    QWidget* galleryPane_ = nullptr;
    QLabel* galleryPreview_ = nullptr;
    QLabel* galleryMeta_ = nullptr;
    QListWidget* galleryStrip_ = nullptr;
    QString selectedPath_;
};

class LiquidGlassStudioApp : public QWidget {
    Q_OBJECT
public:
    explicit LiquidGlassStudioApp(
        DesktopCustomization* prefs,
        WallpaperRenderer* wallpaperRenderer,
        std::function<void()> onChanged,
        QWidget* parent = nullptr
    );
    void refreshTheme();

private:
    class GlassStageWidget;
    DesktopCustomization* prefs_ = nullptr;
    WallpaperRenderer* wallpaperRenderer_ = nullptr;
    std::function<void()> onChanged_;
    GlassStageWidget* stage_ = nullptr;
    QList<QPushButton*> presetBtns_;
    QList<QLabel*> valLabels_;
};

class TerminalApp : public QWidget {
    Q_OBJECT
public:
    explicit TerminalApp(const QString& startDir = QString(), QWidget* parent = nullptr);
    ~TerminalApp() override;

protected:
    void resizeEvent(QResizeEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private slots:
    void onPtyReadable();
    void sendInputLine();

private:
    void startShell(const QString& startDir);
    void syncPtyWindowSize();
    void appendCleanOutput(const QByteArray& raw);

    QPlainTextEdit* output_ = nullptr;
    QLineEdit* input_ = nullptr;
    QSocketNotifier* notifier_ = nullptr;
    QStringList history_;
    int historyIdx_ = 0;
    int masterFd_ = -1;
    int childPid_ = -1;
};

class NotesApp : public QWidget {
    Q_OBJECT
public:
    explicit NotesApp(const QString& filePath = QString(), QWidget* parent = nullptr);
    void loadFile(const QString& path);

private:
    void refreshNotesList();
    void saveFile();
    void createNewNote();

    QListWidget* fileList_ = nullptr;
    QPlainTextEdit* editor_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    QString currentPath_;
};

class CalculatorApp : public QWidget {
    Q_OBJECT
public:
    explicit CalculatorApp(QWidget* parent = nullptr);

protected:
    void keyPressEvent(QKeyEvent* event) override;

private:
    void pressDigit(const QString& d);
    void pressDot();
    void pressOp(const QString& op);
    void pressEquals();
    void pressClear();
    void pressSign();
    void pressPercent();
    void updateDisplay();

    QLabel* exprLabel_ = nullptr;
    QLabel* mainLabel_ = nullptr;
    QString current_ = "0";
    double stored_ = 0.0;
    QString pendingOp_;
    bool resetNext_ = false;
};

class PhotosApp : public QWidget {
    Q_OBJECT
public:
    explicit PhotosApp(
        const QString& initialPath,
        DesktopCustomization* prefs,
        WallpaperRenderer* wallpaperRenderer,
        std::function<void()> onWallpaperChanged,
        QWidget* parent = nullptr
    );
    void showImageFile(const QString& path);

private:
    void loadGallery();
    void selectEntry(int row);

    struct PhotoEntry {
        QString title;
        QString subtitle;
        bool isProcedural = false;
        WallpaperId wpId = WallpaperId::Crimson;
        QString filePath;
    };

    DesktopCustomization* prefs_ = nullptr;
    WallpaperRenderer* wallpaperRenderer_ = nullptr;
    std::function<void()> onWallpaperChanged_;
    QList<PhotoEntry> items_;
    QListWidget* grid_ = nullptr;
    QLabel* preview_ = nullptr;
    QLabel* caption_ = nullptr;
    int selectedIdx_ = 0;
};

class MusicApp : public QWidget {
    Q_OBJECT
public:
    explicit MusicApp(QWidget* parent = nullptr);
    ~MusicApp() override;

private:
    void togglePlay();
    void stopAudio();
    void selectTrack(int idx);

    struct Track { QString title; QString artist; QString duration; QString filePath; int freq; };
    QList<Track> tracks_;
    int currentIdx_ = 0;
    bool playing_ = false;
    QLabel* titleLabel_ = nullptr;
    QLabel* subLabel_ = nullptr;
    QLabel* stateLabel_ = nullptr;
    QPushButton* playBtn_ = nullptr;
    QListWidget* list_ = nullptr;
    qint64 playerPid_ = 0;
};

class MessagesApp : public QWidget {
    Q_OBJECT
public:
    explicit MessagesApp(QWidget* parent = nullptr);
};

class MailApp : public QWidget {
    Q_OBJECT
public:
    explicit MailApp(QWidget* parent = nullptr);
};

class InstallerApp : public QWidget {
    Q_OBJECT
public:
    explicit InstallerApp(const DesktopCustomization* prefs, QWidget* parent = nullptr);

private:
    void refreshDisks();
    void startUsbInstall();

    const DesktopCustomization* prefs_ = nullptr;
    QTableWidget* internalDiskTable_ = nullptr;
    QComboBox* usbDriveCombo_ = nullptr;
    QCheckBox* showAllDrivesChk_ = nullptr;
    QLineEdit* hostEdit_ = nullptr;
    QLineEdit* userEdit_ = nullptr;
    QLineEdit* passEdit_ = nullptr;
    QCheckBox* deleteIsoChk_ = nullptr;
    QLineEdit* isoPathEdit_ = nullptr;
    QPushButton* browseIsoBtn_ = nullptr;
    QPushButton* installUsbBtn_ = nullptr;
    QProgressBar* progressBar_ = nullptr;
    QPlainTextEdit* logView_ = nullptr;
};

class SettingsApp : public QWidget {
    Q_OBJECT
public:
    explicit SettingsApp(
        const QString& initialSection,
        SysInfoReader* reader,
        DesktopCustomization* prefs,
        WallpaperRenderer* wallpaperRenderer,
        std::function<void()> onChanged,
        std::function<void()> onLockScreen,
        std::function<void()> onOpenInstaller = {},
        QWidget* parent = nullptr
    );
    void selectSection(const QString& id);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void refreshLiveSystemPanels();
    void refreshWifiList();
    void refreshBluetoothDevices();

    SysInfoReader* reader_ = nullptr;
    DesktopCustomization* prefs_ = nullptr;
    WallpaperRenderer* wallpaperRenderer_ = nullptr;
    std::function<void()> onChanged_;
    std::function<void()> onLockScreen_;
    std::function<void()> onOpenInstaller_;

    QLineEdit* sidebarSearch_ = nullptr;
    QList<QPair<QString, QPushButton*>> navButtons_;
    QHash<QString, int> sectionIndex_;
    QStackedWidget* stack_ = nullptr;

    // Wi-Fi & Bluetooth panels
    QLabel* wifiStatusLbl_ = nullptr;
    QTableWidget* wifiTable_ = nullptr;
    QLabel* btStatusLbl_ = nullptr;
    QTableWidget* btTable_ = nullptr;

    // Hardware & Drivers + Monitor live views
    QWidget* inputPad_ = nullptr;
    QLabel* mouseReadout_ = nullptr;
    QLabel* keyReadout_ = nullptr;
    QPlainTextEdit* lsmodView_ = nullptr;
    QPlainTextEdit* xinputView_ = nullptr;
    QPlainTextEdit* pciView_ = nullptr;
    QProgressBar* cpuBar_ = nullptr;
    QProgressBar* memBar_ = nullptr;
    QLabel* cpuVal_ = nullptr;
    QLabel* memVal_ = nullptr;
    QTableWidget* procTable_ = nullptr;
    QTableWidget* aptTable_ = nullptr;
    QLineEdit* aptSearch_ = nullptr;
    QLabel* aptStatus_ = nullptr;
    QTimer* liveTimer_ = nullptr;
};

} // namespace chapri
