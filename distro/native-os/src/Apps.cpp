#include "Apps.h"
#include "GlassRenderer.h"
#include "Icons.h"

#include <QAbstractItemView>
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QColor>
#include <QComboBox>
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QImage>
#include <QInputDialog>
#include <QKeyEvent>
#include <QLocale>
#include <QMenu>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPair>
#include <QPixmap>
#include <QProcess>
#include <QRegularExpression>
#include <QScrollArea>
#include <QSlider>
#include <QSplitter>
#include <QTextCursor>
#include <QVBoxLayout>

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <csignal>
#include <cstdlib>
#include <fcntl.h>
#include <pty.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <termios.h>
#include <unistd.h>

namespace chapri {

namespace {

QString formatBytes(qint64 bytes) {
    return QLocale().formattedDataSize(bytes, 1, QLocale::DataSizeTraditionalFormat);
}

QString tagColorHex(const QString& tag) {
    if (tag == "red") return "#EF4444";
    if (tag == "orange") return "#F97316";
    if (tag == "yellow") return "#EAB308";
    if (tag == "green") return "#22C55E";
    if (tag == "blue") return "#3B82F6";
    if (tag == "purple") return "#A855F7";
    return "#71717A";
}

QString commonWidgetCss(bool dark) {
    return QString(
        "QWidget { color: %1; font-family: 'Inter', sans-serif; font-size: 12px; }"
        "QLineEdit, QPlainTextEdit, QComboBox { background: %2; color: %1; border: 1px solid %3; border-radius: 7px; padding: 5px 8px; }"
        "QTableWidget, QListWidget { background: transparent; color: %1; border: none; outline: none; }"
        "QHeaderView::section { background: %2; color: %4; border: none; border-bottom: 1px solid %3; padding: 5px 8px; font-weight: 600; font-size: 11px; }"
        "QPushButton { background: %2; color: %1; border: 1px solid %3; border-radius: 7px; padding: 5px 10px; font-weight: 500; }"
        "QPushButton:hover { background: rgba(59,130,246,0.22); border-color: #3b82f6; }"
        "QScrollArea { background: transparent; border: none; }"
    ).arg(
        dark ? "#F4F4F5" : "#18181B",
        dark ? "rgba(255,255,255,0.07)" : "rgba(0,0,0,0.05)",
        dark ? "rgba(255,255,255,0.12)" : "rgba(0,0,0,0.11)",
        dark ? "#A1A1AA" : "#52525B"
    );
}

QString readTextSnippet(const QString& path, qint64 maxBytes = 64000) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    return QString::fromUtf8(f.read(maxBytes));
}

} // namespace

// ============================================================================
// 1. FilesApp (Thunar File Manager)
// ============================================================================

FilesApp::FilesApp(
    const QString& initialPath,
    const DesktopCustomization* prefs,
    QHash<QString, QStringList>* tagsStore,
    std::function<void(const QString&)> onOpenFile,
    std::function<void(const QString&)> onOpenTerminalAt,
    std::function<void(const QString&)> onQuickLook,
    std::function<void(const QString&)> onGetInfo,
    std::function<void()> onTrashChanged,
    QWidget* parent
)
    : QWidget(parent)
    , prefs_(prefs)
    , tagsStore_(tagsStore)
    , onOpenFile_(std::move(onOpenFile))
    , onOpenTerminalAt_(std::move(onOpenTerminalAt))
    , onQuickLook_(std::move(onQuickLook))
    , onGetInfo_(std::move(onGetInfo))
    , onTrashChanged_(std::move(onTrashChanged)) {
    setFocusPolicy(Qt::StrongFocus);
    const bool dark = prefs_ ? prefs_->darkMode : true;
    setStyleSheet(commonWidgetCss(dark));

    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // Sidebar
    auto* sidebar = new QWidget(this);
    sidebar->setFixedWidth(188);
    sidebar->setStyleSheet(QString("background: %1; border-right: 1px solid %2;")
        .arg(dark ? "rgba(24,24,27,0.45)" : "rgba(255,255,255,0.48)",
             dark ? "rgba(255,255,255,0.10)" : "rgba(0,0,0,0.08)"));
    auto* sbLay = new QVBoxLayout(sidebar);
    sbLay->setContentsMargins(8, 10, 8, 10);
    sbLay->setSpacing(2);

    auto addHeader = [&](const QString& txt) {
        auto* lbl = new QLabel(txt, sidebar);
        lbl->setStyleSheet("color: #71717A; font-size: 11px; font-weight: 600; padding: 6px 8px 2px 8px; border: none; background: transparent;");
        sbLay->addWidget(lbl);
    };

    auto addNavBtn = [&](const QString& label, const QString& iconKind, const std::function<void()>& onClick) {
        auto* btn = new QPushButton(label, sidebar);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setStyleSheet(QString(
            "QPushButton { text-align: left; border: none; background: transparent; padding: 5px 8px; border-radius: 7px; font-size: 12px; color: %1; }"
            "QPushButton:hover { background: %2; }"
        ).arg(dark ? "#E4E4E7" : "#27272A", dark ? "rgba(255,255,255,0.09)" : "rgba(0,0,0,0.06)"));
        btn->setIcon(QIcon(Icons::filePixmap(iconKind, 18)));
        btn->setIconSize(QSize(16, 16));
        connect(btn, &QPushButton::clicked, this, [onClick]() { if (onClick) onClick(); });
        sbLay->addWidget(btn);
        return btn;
    };

    addHeader("Favorites");
    addNavBtn("Recents", "txt", [this]() {
        viewingRecents_ = true; viewingTrash_ = false; viewingApps_ = false; filterTag_.clear();
        reloadListing();
    });
    addNavBtn("Applications", "folder-applications", [this]() {
        viewingApps_ = true; viewingRecents_ = false; viewingTrash_ = false; filterTag_.clear();
        reloadListing();
    });
    const QString home = QDir::homePath();
    addNavBtn("Desktop",   "folder-desktop",   [this, home]() { navigateTo(home + "/Desktop"); });
    addNavBtn("Documents", "folder-documents", [this, home]() { navigateTo(home + "/Documents"); });
    addNavBtn("Downloads", "folder-downloads", [this, home]() { navigateTo(home + "/Downloads"); });
    addNavBtn("Pictures",  "folder-pictures",  [this, home]() { navigateTo(home + "/Pictures"); });
    addNavBtn("Music",     "folder-music",     [this, home]() { navigateTo(home + "/Music"); });
    addNavBtn("Projects",  "folder-projects",  [this, home]() { navigateTo(home + "/Projects"); });

    addHeader("Locations");
    addNavBtn("Linux Root (/)", "disk", [this]() { navigateTo("/"); });
    trashSidebarBtn_ = addNavBtn("Trash", "txt", [this]() { showTrash(); });
    trashSidebarBtn_->setIcon(Icons::appIcon(TrashHelper::itemCount() > 0 ? "trash-full" : "trash", 16));

    addHeader("Tags");
    const QStringList tagKeys = {"red", "orange", "yellow", "green", "blue", "purple"};
    const QStringList tagNames = {"Red", "Orange", "Yellow", "Green", "Blue", "Purple"};
    for (int i = 0; i < tagKeys.size(); ++i) {
        const QString tk = tagKeys[i];
        auto* tbtn = new QPushButton("  ●  " + tagNames[i], sidebar);
        tbtn->setCursor(Qt::PointingHandCursor);
        tbtn->setStyleSheet(QString(
            "QPushButton { text-align: left; border: none; background: transparent; padding: 4px 8px; border-radius: 7px; font-size: 12px; color: %1; }"
            "QPushButton:hover { background: rgba(255,255,255,0.08); }"
        ).arg(tagColorHex(tk)));
        connect(tbtn, &QPushButton::clicked, this, [this, tk]() {
            filterTag_ = (filterTag_ == tk) ? QString() : tk;
            viewingRecents_ = false; viewingTrash_ = false; viewingApps_ = false;
            reloadListing();
        });
        sbLay->addWidget(tbtn);
    }
    sbLay->addStretch();

    // Right main pane
    auto* mainPane = new QWidget(this);
    auto* mpLay = new QVBoxLayout(mainPane);
    mpLay->setContentsMargins(0, 0, 0, 0);
    mpLay->setSpacing(0);

    // Toolbar
    auto* toolbar = new QWidget(mainPane);
    toolbar->setFixedHeight(44);
    toolbar->setStyleSheet(QString("background: %1; border-bottom: 1px solid %2;")
        .arg(dark ? "rgba(24,24,27,0.55)" : "rgba(255,255,255,0.65)",
             dark ? "rgba(255,255,255,0.10)" : "rgba(0,0,0,0.08)"));
    auto* tbLay = new QHBoxLayout(toolbar);
    tbLay->setContentsMargins(12, 0, 12, 0);
    tbLay->setSpacing(6);

    backBtn_ = new QPushButton("<", toolbar);
    fwdBtn_ = new QPushButton(">", toolbar);
    backBtn_->setFixedSize(26, 26);
    fwdBtn_->setFixedSize(26, 26);
    titleLabel_ = new QLabel("Desktop", toolbar);
    titleLabel_->setStyleSheet("font-weight: 700; font-size: 13px; border: none; background: transparent;");

    auto* iconsBtn = new QPushButton("Icons", toolbar);
    auto* listBtn = new QPushButton("List", toolbar);
    auto* colsBtn = new QPushButton("Columns", toolbar);
    auto* galBtn = new QPushButton("Gallery", toolbar);
    auto* newFldBtn = new QPushButton("+ Folder", toolbar);
    auto* termBtn = new QPushButton("Terminal", toolbar);

    searchEdit_ = new QLineEdit(toolbar);
    searchEdit_->setPlaceholderText("Search");
    searchEdit_->setFixedWidth(150);

    tbLay->addWidget(backBtn_);
    tbLay->addWidget(fwdBtn_);
    tbLay->addSpacing(6);
    tbLay->addWidget(titleLabel_);
    tbLay->addStretch();
    tbLay->addWidget(iconsBtn);
    tbLay->addWidget(listBtn);
    tbLay->addWidget(colsBtn);
    tbLay->addWidget(galBtn);
    tbLay->addSpacing(4);
    tbLay->addWidget(newFldBtn);
    tbLay->addWidget(termBtn);
    tbLay->addWidget(searchEdit_);

    // View stack
    viewStack_ = new QStackedWidget(mainPane);

    iconList_ = new QListWidget(viewStack_);
    iconList_->setViewMode(QListView::IconMode);
    iconList_->setResizeMode(QListView::Adjust);
    iconList_->setMovement(QListView::Static);
    iconList_->setIconSize(QSize(56, 56));
    iconList_->setGridSize(QSize(102, 98));
    iconList_->setSpacing(8);
    iconList_->setWordWrap(true);
    iconList_->setContextMenuPolicy(Qt::CustomContextMenu);

    tableList_ = new QTableWidget(viewStack_);
    tableList_->setColumnCount(4);
    tableList_->setHorizontalHeaderLabels({"Name", "Date Modified", "Size", "Kind"});
    tableList_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    tableList_->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableList_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tableList_->verticalHeader()->hide();
    tableList_->setShowGrid(false);
    tableList_->setContextMenuPolicy(Qt::CustomContextMenu);

    galleryPane_ = new QWidget(viewStack_);
    auto* gpLay = new QVBoxLayout(galleryPane_);
    galleryPreview_ = new QLabel(galleryPane_);
    galleryPreview_->setAlignment(Qt::AlignCenter);
    galleryMeta_ = new QLabel(galleryPane_);
    galleryMeta_->setAlignment(Qt::AlignCenter);
    galleryMeta_->setStyleSheet("color: #A1A1AA; font-size: 11px;");
    galleryStrip_ = new QListWidget(galleryPane_);
    galleryStrip_->setFlow(QListView::LeftToRight);
    galleryStrip_->setFixedHeight(84);
    galleryStrip_->setIconSize(QSize(44, 44));
    gpLay->addWidget(galleryPreview_, 1);
    gpLay->addWidget(galleryMeta_);
    gpLay->addWidget(galleryStrip_);

    viewStack_->addWidget(iconList_);
    viewStack_->addWidget(tableList_);
    viewStack_->addWidget(galleryPane_);

    // Footer status bar
    auto* footer = new QWidget(mainPane);
    footer->setFixedHeight(26);
    footer->setStyleSheet(QString("border-top: 1px solid %1; background: %2;")
        .arg(dark ? "rgba(255,255,255,0.08)" : "rgba(0,0,0,0.06)",
             dark ? "rgba(24,24,27,0.35)" : "rgba(255,255,255,0.45)"));
    auto* fLay = new QHBoxLayout(footer);
    fLay->setContentsMargins(12, 0, 12, 0);
    pathLabel_ = new QLabel(footer);
    pathLabel_->setStyleSheet("color: #71717A; font-size: 11px; border: none; background: transparent;");
    statusLabel_ = new QLabel(footer);
    statusLabel_->setStyleSheet("color: #71717A; font-size: 11px; border: none; background: transparent;");
    fLay->addWidget(pathLabel_);
    fLay->addStretch();
    fLay->addWidget(statusLabel_);

    mpLay->addWidget(toolbar);
    mpLay->addWidget(viewStack_, 1);
    mpLay->addWidget(footer);

    root->addWidget(sidebar);
    root->addWidget(mainPane, 1);

    connect(backBtn_, &QPushButton::clicked, this, [this]() {
        if (historyIndex_ > 0) {
            historyIndex_--;
            viewingRecents_ = false; viewingTrash_ = false; viewingApps_ = false; filterTag_.clear();
            currentDir_ = history_[historyIndex_];
            reloadListing();
        }
    });
    connect(fwdBtn_, &QPushButton::clicked, this, [this]() {
        if (historyIndex_ + 1 < history_.size()) {
            historyIndex_++;
            viewingRecents_ = false; viewingTrash_ = false; viewingApps_ = false; filterTag_.clear();
            currentDir_ = history_[historyIndex_];
            reloadListing();
        }
    });

    connect(iconsBtn, &QPushButton::clicked, this, [this]() { viewMode_ = ViewMode::Icons; renderView(); });
    connect(listBtn, &QPushButton::clicked, this, [this]() { viewMode_ = ViewMode::List; renderView(); });
    connect(colsBtn, &QPushButton::clicked, this, [this]() { viewMode_ = ViewMode::Columns; renderView(); });
    connect(galBtn, &QPushButton::clicked, this, [this]() { viewMode_ = ViewMode::Gallery; renderView(); });

    connect(newFldBtn, &QPushButton::clicked, this, [this]() {
        if (viewingTrash_ || viewingApps_ || viewingRecents_) return;
        bool ok = false;
        QString name = QInputDialog::getText(this, "New Folder", "Folder name:", QLineEdit::Normal, "New Folder", &ok);
        if (ok && !name.trimmed().isEmpty()) {
            QDir(currentDir_).mkdir(name.trimmed());
            reloadListing();
            if (onTrashChanged_) onTrashChanged_();
        }
    });
    connect(termBtn, &QPushButton::clicked, this, [this]() {
        if (onOpenTerminalAt_) onOpenTerminalAt_(currentDir_.isEmpty() ? QDir::homePath() : currentDir_);
    });
    connect(searchEdit_, &QLineEdit::textChanged, this, [this]() { reloadListing(); });

    connect(iconList_, &QListWidget::itemClicked, this, [this](QListWidgetItem* item) {
        selectedPath_ = item->data(Qt::UserRole).toString();
    });
    connect(iconList_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* item) {
        QString p = item->data(Qt::UserRole).toString();
        if (p.startsWith("app://")) {
            if (onOpenFile_) onOpenFile_(p);
            return;
        }
        QFileInfo fi(p);
        if (fi.isDir() && !viewingTrash_) navigateTo(p);
        else if (onOpenFile_) onOpenFile_(p);
    });
    connect(iconList_, &QListWidget::customContextMenuRequested, this, [this](const QPoint& pt) {
        QListWidgetItem* it = iconList_->itemAt(pt);
        showContextMenuForPath(it ? it->data(Qt::UserRole).toString() : QString(), iconList_->mapToGlobal(pt));
    });

    connect(tableList_, &QTableWidget::cellClicked, this, [this](int r, int) {
        if (auto* it = tableList_->item(r, 0)) selectedPath_ = it->data(Qt::UserRole).toString();
    });
    connect(tableList_, &QTableWidget::cellDoubleClicked, this, [this](int r, int) {
        if (auto* it = tableList_->item(r, 0)) {
            QString p = it->data(Qt::UserRole).toString();
            QFileInfo fi(p);
            if (fi.isDir() && !viewingTrash_) navigateTo(p);
            else if (onOpenFile_) onOpenFile_(p);
        }
    });
    connect(tableList_, &QTableWidget::customContextMenuRequested, this, [this](const QPoint& pt) {
        int r = tableList_->rowAt(pt.y());
        QString p = (r >= 0 && tableList_->item(r, 0)) ? tableList_->item(r, 0)->data(Qt::UserRole).toString() : QString();
        showContextMenuForPath(p, tableList_->viewport()->mapToGlobal(pt));
    });

    connect(galleryStrip_, &QListWidget::currentRowChanged, this, [this](int row) {
        if (row < 0 || row >= currentEntries_.size()) return;
        const QFileInfo& fi = currentEntries_[row];
        selectedPath_ = fi.absoluteFilePath();
        QPixmap px;
        if (Icons::fileKindForPath(selectedPath_) == "image") {
            px = QPixmap(selectedPath_).scaled(360, 220, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        } else {
            px = Icons::filePixmap(Icons::fileKindForPath(selectedPath_), 112, Icons::badgeForPath(selectedPath_));
        }
        galleryPreview_->setPixmap(px);
        galleryMeta_->setText(QString("%1  ·  %2  ·  %3")
            .arg(fi.fileName(), fi.isDir() ? "Folder" : formatBytes(fi.size()), fi.lastModified().toString("MMM d, yyyy hh:mm")));
    });

    navigateTo(initialPath.isEmpty() ? (home + "/Desktop") : initialPath);
}

void FilesApp::navigateTo(const QString& path) {
    QString clean = QDir(path).absolutePath();
    if (clean.isEmpty()) clean = "/";
    viewingRecents_ = false;
    viewingTrash_ = false;
    viewingApps_ = false;
    filterTag_.clear();
    if (historyIndex_ < 0 || history_[historyIndex_] != clean) {
        history_ = history_.mid(0, historyIndex_ + 1);
        history_.append(clean);
        historyIndex_ = history_.size() - 1;
    }
    currentDir_ = clean;
    reloadListing();
}

void FilesApp::showTrash() {
    viewingTrash_ = true;
    viewingRecents_ = false;
    viewingApps_ = false;
    filterTag_.clear();
    currentDir_ = TrashHelper::filesDir();
    reloadListing();
}

void FilesApp::refresh() {
    reloadListing();
}

void FilesApp::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_Space && !selectedPath_.isEmpty()) {
        if (onQuickLook_) onQuickLook_(selectedPath_);
        event->accept();
        return;
    }
    QWidget::keyPressEvent(event);
}

void FilesApp::reloadListing() {
    currentEntries_.clear();
    const QString query = searchEdit_->text().trimmed().toLower();

    if (viewingApps_) {
        titleLabel_->setText("Applications");
        pathLabel_->setText("/Applications (Chapri OS Native Suite)");
    } else if (!filterTag_.isEmpty()) {
        titleLabel_->setText(filterTag_.left(1).toUpper() + filterTag_.mid(1) + " Tag");
        pathLabel_->setText("Tagged items");
        if (tagsStore_) {
            for (auto it = tagsStore_->begin(); it != tagsStore_->end(); ++it) {
                if (it.value().contains(filterTag_) && QFileInfo::exists(it.key())) {
                    currentEntries_.append(QFileInfo(it.key()));
                }
            }
        }
    } else if (viewingRecents_) {
        titleLabel_->setText("Recents");
        pathLabel_->setText("~/Desktop, ~/Documents, ~/Downloads, ~/Pictures");
        const QString h = QDir::homePath();
        for (const QString& sub : {h + "/Desktop", h + "/Documents", h + "/Downloads", h + "/Pictures", h + "/Projects"}) {
            QDir d(sub);
            for (const QFileInfo& fi : d.entryInfoList(QDir::Files | QDir::NoDotAndDotDot)) {
                currentEntries_.append(fi);
            }
        }
        std::sort(currentEntries_.begin(), currentEntries_.end(), [](const QFileInfo& a, const QFileInfo& b) {
            return a.lastModified() > b.lastModified();
        });
    } else if (viewingTrash_) {
        titleLabel_->setText("Trash");
        pathLabel_->setText("~/.local/share/Trash/files");
        QDir d(TrashHelper::filesDir());
        currentEntries_ = d.entryInfoList(QDir::NoDotAndDotDot | QDir::AllEntries);
    } else {
        QFileInfo dirFi(currentDir_);
        titleLabel_->setText(currentDir_ == "/" ? "Linux Root (/)" : (dirFi.fileName().isEmpty() ? currentDir_ : dirFi.fileName()));
        pathLabel_->setText(currentDir_);
        QDir d(currentDir_);
        currentEntries_ = d.entryInfoList(QDir::NoDotAndDotDot | QDir::AllEntries, QDir::DirsFirst | QDir::Name);
    }

    if (!query.isEmpty() && !viewingApps_) {
        QList<QFileInfo> filtered;
        for (const QFileInfo& fi : currentEntries_) {
            if (fi.fileName().toLower().contains(query)) filtered.append(fi);
        }
        currentEntries_ = filtered;
    }

    backBtn_->setEnabled(historyIndex_ > 0);
    fwdBtn_->setEnabled(historyIndex_ + 1 < history_.size());

    if (trashSidebarBtn_) {
        int tc = TrashHelper::itemCount();
        trashSidebarBtn_->setText(tc > 0 ? QString("Trash (%1)").arg(tc) : "Trash");
        trashSidebarBtn_->setIcon(Icons::appIcon(tc > 0 ? "trash-full" : "trash", 16));
    }

    renderView();
}

void FilesApp::renderView() {
    iconList_->clear();
    tableList_->setRowCount(0);
    galleryStrip_->clear();

    if (viewingApps_) {
        viewStack_->setCurrentWidget(iconList_);
        int count = 0;
        const QString query = searchEdit_->text().trimmed().toLower();
        for (const auto& app : allAppsMeta()) {
            if (app.id == AppId::Trash || app.id == AppId::Launchpad) continue;
            if (!query.isEmpty() && !app.label.toLower().contains(query)) continue;
            auto* it = new QListWidgetItem(Icons::appIcon(app.key, 56), app.label);
            it->setData(Qt::UserRole, "app://" + app.key);
            it->setTextAlignment(Qt::AlignHCenter);
            iconList_->addItem(it);
            ++count;
        }
        statusLabel_->setText(QString("%1 applications").arg(count));
        return;
    }

    if (viewMode_ == ViewMode::Icons) {
        viewStack_->setCurrentWidget(iconList_);
        for (const QFileInfo& fi : currentEntries_) {
            QString kind = Icons::fileKindForPath(fi.absoluteFilePath());
            QString badge = Icons::badgeForPath(fi.absoluteFilePath());
            auto* it = new QListWidgetItem(QIcon(Icons::filePixmap(kind, 56, badge)), fi.fileName());
            it->setData(Qt::UserRole, fi.absoluteFilePath());
            it->setTextAlignment(Qt::AlignHCenter);
            iconList_->addItem(it);
        }
    } else if (viewMode_ == ViewMode::List || viewMode_ == ViewMode::Columns) {
        viewStack_->setCurrentWidget(tableList_);
        tableList_->setRowCount(currentEntries_.size());
        for (int r = 0; r < currentEntries_.size(); ++r) {
            const QFileInfo& fi = currentEntries_[r];
            QString kind = Icons::fileKindForPath(fi.absoluteFilePath());
            auto* nameItem = new QTableWidgetItem(QIcon(Icons::filePixmap(kind, 20, Icons::badgeForPath(fi.absoluteFilePath()))), fi.fileName());
            nameItem->setData(Qt::UserRole, fi.absoluteFilePath());
            auto* modItem = new QTableWidgetItem(fi.lastModified().toString("MMM d, yyyy hh:mm"));
            auto* sizeItem = new QTableWidgetItem(fi.isDir() ? "--" : formatBytes(fi.size()));
            auto* kindItem = new QTableWidgetItem(fi.isDir() ? "Folder" : (fi.suffix().isEmpty() ? "Document" : fi.suffix().toUpper() + " File"));
            tableList_->setItem(r, 0, nameItem);
            tableList_->setItem(r, 1, modItem);
            tableList_->setItem(r, 2, sizeItem);
            tableList_->setItem(r, 3, kindItem);
        }
    } else {
        viewStack_->setCurrentWidget(galleryPane_);
        for (const QFileInfo& fi : currentEntries_) {
            QString kind = Icons::fileKindForPath(fi.absoluteFilePath());
            auto* it = new QListWidgetItem(QIcon(Icons::filePixmap(kind, 44, Icons::badgeForPath(fi.absoluteFilePath()))), fi.fileName());
            it->setData(Qt::UserRole, fi.absoluteFilePath());
            galleryStrip_->addItem(it);
        }
        if (galleryStrip_->count() > 0) galleryStrip_->setCurrentRow(0);
        else {
            galleryPreview_->clear();
            galleryMeta_->setText("Empty folder");
        }
    }

    statusLabel_->setText(QString("%1 item%2").arg(currentEntries_.size()).arg(currentEntries_.size() == 1 ? "" : "s"));
}

QString FilesApp::currentSelectedPath() const {
    return selectedPath_;
}

void FilesApp::showContextMenuForPath(const QString& path, const QPoint& globalPos) {
    QMenu menu(this);
    if (viewingTrash_) {
        if (!path.isEmpty()) {
            connect(menu.addAction("Put Back"), &QAction::triggered, this, [this, path]() {
                TrashHelper::restoreFromTrash(QFileInfo(path).fileName());
                reloadListing();
                if (onTrashChanged_) onTrashChanged_();
            });
            menu.addSeparator();
        }
        connect(menu.addAction("Empty Trash"), &QAction::triggered, this, [this]() {
            TrashHelper::emptyTrash();
            reloadListing();
            if (onTrashChanged_) onTrashChanged_();
        });
        menu.exec(globalPos);
        return;
    }

    if (!path.isEmpty() && !path.startsWith("app://")) {
        QFileInfo fi(path);
        connect(menu.addAction("Open"), &QAction::triggered, this, [this, fi]() {
            if (fi.isDir()) navigateTo(fi.absoluteFilePath());
            else if (onOpenFile_) onOpenFile_(fi.absoluteFilePath());
        });
        connect(menu.addAction("Quick Look"), &QAction::triggered, this, [this, path]() {
            if (onQuickLook_) onQuickLook_(path);
        });
        if (fi.isDir()) {
            connect(menu.addAction("Open Terminal Here"), &QAction::triggered, this, [this, path]() {
                if (onOpenTerminalAt_) onOpenTerminalAt_(path);
            });
        }
        connect(menu.addAction("Get Info"), &QAction::triggered, this, [this, path]() {
            if (onGetInfo_) onGetInfo_(path);
        });
        menu.addSeparator();
        connect(menu.addAction("Rename"), &QAction::triggered, this, [this, fi]() {
            bool ok = false;
            QString nn = QInputDialog::getText(this, "Rename", "New name:", QLineEdit::Normal, fi.fileName(), &ok);
            if (ok && !nn.trimmed().isEmpty() && nn.trimmed() != fi.fileName()) {
                QFile::rename(fi.absoluteFilePath(), fi.absolutePath() + "/" + nn.trimmed());
                reloadListing();
                if (onTrashChanged_) onTrashChanged_();
            }
        });
        connect(menu.addAction("Duplicate"), &QAction::triggered, this, [this, fi]() {
            if (fi.isFile()) {
                QString copy = fi.absolutePath() + "/" + fi.completeBaseName() + " copy" +
                               (fi.suffix().isEmpty() ? "" : ("." + fi.suffix()));
                QFile::copy(fi.absoluteFilePath(), copy);
                reloadListing();
                if (onTrashChanged_) onTrashChanged_();
            }
        });
        QMenu* tagsMenu = menu.addMenu("Tags");
        for (const QString& tk : {"red", "orange", "yellow", "green", "blue", "purple"}) {
            connect(tagsMenu->addAction(tk.left(1).toUpper() + tk.mid(1)), &QAction::triggered, this, [this, path, tk]() {
                if (!tagsStore_) return;
                QStringList list = tagsStore_->value(path);
                if (list.contains(tk)) list.removeAll(tk);
                else list.append(tk);
                (*tagsStore_)[path] = list;
                DesktopMetadataStore::saveTags(*tagsStore_);
            });
        }
        menu.addSeparator();
        connect(menu.addAction("Move to Trash"), &QAction::triggered, this, [this, path]() {
            TrashHelper::moveToTrash(path);
            reloadListing();
            if (onTrashChanged_) onTrashChanged_();
        });
    } else if (!viewingApps_ && !viewingRecents_) {
        connect(menu.addAction("New Folder"), &QAction::triggered, this, [this]() {
            bool ok = false;
            QString name = QInputDialog::getText(this, "New Folder", "Folder name:", QLineEdit::Normal, "New Folder", &ok);
            if (ok && !name.trimmed().isEmpty()) {
                QDir(currentDir_).mkdir(name.trimmed());
                reloadListing();
            }
        });
        connect(menu.addAction("New Document"), &QAction::triggered, this, [this]() {
            bool ok = false;
            QString name = QInputDialog::getText(this, "New Document", "Filename:", QLineEdit::Normal, "Note.md", &ok);
            if (ok && !name.trimmed().isEmpty()) {
                QFile f(currentDir_ + "/" + name.trimmed());
                if (f.open(QIODevice::WriteOnly)) f.write("# " + name.trimmed().toUtf8() + "\n");
                reloadListing();
            }
        });
        connect(menu.addAction("Open Terminal Here"), &QAction::triggered, this, [this]() {
            if (onOpenTerminalAt_) onOpenTerminalAt_(currentDir_);
        });
    }
    menu.exec(globalPos);
}

// ============================================================================
// 2. LiquidGlassStudioApp (Interactive Optical Refraction Studio)
// ============================================================================

class LiquidGlassStudioApp::GlassStageWidget : public QWidget {
public:
    GlassStageWidget(DesktopCustomization* prefs, WallpaperRenderer* wp, QWidget* parent)
        : QWidget(parent), prefs_(prefs), wp_(wp) {
        setMouseTracking(true);
    }

    void invalidateGlass() {
        cachedPill_ = QImage();
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        if (!prefs_ || !wp_) return;
        const QImage& scene = wp_->renderToScene(size(), prefs_->wallpaper, prefs_->customWallpaperPath);
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.drawImage(rect(), scene);

        // Reference typography & grid behind pill so user immediately sees bending & dispersion
        p.setPen(QColor(255, 255, 255, 95));
        QFont f("Inter", 13, QFont::Medium);
        p.setFont(f);
        p.drawText(QRect(24, 24, width() - 48, 36), Qt::AlignLeft | Qt::AlignVCenter,
                   "Snell Meniscus Refraction · RGB Chromatic Dispersion");

        if (pillPos_.isNull()) {
            pillPos_ = QPoint(qMax(24, (width() - 280) / 2), qMax(60, (height() - 96) / 2));
        }
        QRect pillRect(pillPos_.x(), pillPos_.y(), 280, 92);

        if (cachedPill_.isNull() || cachedRect_ != pillRect) {
            cachedPill_ = GlassRenderer::renderGlassPanel(scene, pillRect, 46.0, prefs_->glass, prefs_->darkMode);
            cachedRect_ = pillRect;
        }
        p.drawImage(pillRect.topLeft(), cachedPill_);

        p.setPen(QColor(255, 255, 255, 235));
        QFont pf("Inter", 13, QFont::DemiBold);
        p.setFont(pf);
        p.drawText(pillRect, Qt::AlignCenter,
                   QString("%1 Glass").arg(prefs_->glass.preset.left(1).toUpper() + prefs_->glass.preset.mid(1)));

        p.setPen(QColor(255, 255, 255, 130));
        QFont hf("Inter", 10, QFont::Normal);
        p.setFont(hf);
        p.drawText(QRect(0, height() - 32, width(), 24), Qt::AlignCenter,
                   "Drag the glass pill across wallpaper curves to test refraction");
    }

    void mousePressEvent(QMouseEvent* e) override {
        QRect pillRect(pillPos_.x(), pillPos_.y(), 280, 92);
        const QPoint ep = e->position().toPoint();
        if (pillRect.contains(ep)) {
            dragging_ = true;
            dragOffset_ = ep - pillPos_;
            setCursor(Qt::ClosedHandCursor);
        }
    }

    void mouseMoveEvent(QMouseEvent* e) override {
        const QPoint ep = e->position().toPoint();
        if (dragging_) {
            QPoint np = ep - dragOffset_;
            np.setX(qBound(8, np.x(), qMax(8, width() - 288)));
            np.setY(qBound(8, np.y(), qMax(8, height() - 100)));
            pillPos_ = np;
            invalidateGlass();
        } else {
            QRect pillRect(pillPos_.x(), pillPos_.y(), 280, 92);
            setCursor(pillRect.contains(ep) ? Qt::OpenHandCursor : Qt::ArrowCursor);
        }
    }

    void mouseReleaseEvent(QMouseEvent*) override {
        dragging_ = false;
        setCursor(Qt::ArrowCursor);
    }

private:
    DesktopCustomization* prefs_ = nullptr;
    WallpaperRenderer* wp_ = nullptr;
    QPoint pillPos_;
    bool dragging_ = false;
    QPoint dragOffset_;
    QImage cachedPill_;
    QRect cachedRect_;
};

LiquidGlassStudioApp::LiquidGlassStudioApp(
    DesktopCustomization* prefs,
    WallpaperRenderer* wallpaperRenderer,
    std::function<void()> onChanged,
    QWidget* parent
)
    : QWidget(parent)
    , prefs_(prefs)
    , wallpaperRenderer_(wallpaperRenderer)
    , onChanged_(std::move(onChanged)) {
    const bool dark = prefs_ ? prefs_->darkMode : true;
    setStyleSheet(commonWidgetCss(dark));

    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    stage_ = new GlassStageWidget(prefs_, wallpaperRenderer_, this);

    auto* ctrl = new QWidget(this);
    ctrl->setFixedWidth(272);
    ctrl->setStyleSheet(QString("background: %1; border-left: 1px solid %2;")
        .arg(dark ? "rgba(18,18,22,0.88)" : "rgba(255,255,255,0.88)",
             dark ? "rgba(255,255,255,0.10)" : "rgba(0,0,0,0.08)"));
    auto* cLay = new QVBoxLayout(ctrl);
    cLay->setContentsMargins(16, 16, 16, 16);
    cLay->setSpacing(10);

    auto* pTitle = new QLabel("Optical Presets", ctrl);
    pTitle->setStyleSheet("font-weight: 700; font-size: 12px; border: none; background: transparent;");
    cLay->addWidget(pTitle);

    auto* presetRow = new QHBoxLayout();
    presetRow->setSpacing(6);
    const QList<GlassParams> presets = {GlassParams::regular(), GlassParams::clear(), GlassParams::frosted()};
    for (const auto& gp : presets) {
        QString lbl = gp.preset.left(1).toUpper() + gp.preset.mid(1);
        auto* btn = new QPushButton(lbl, ctrl);
        btn->setCursor(Qt::PointingHandCursor);
        presetBtns_.append(btn);
        presetRow->addWidget(btn);
        connect(btn, &QPushButton::clicked, this, [this, gp]() {
            if (!prefs_) return;
            prefs_->glass = gp;
            stage_->invalidateGlass();
            if (onChanged_) onChanged_();
            refreshTheme();
        });
    }
    cLay->addLayout(presetRow);

    struct SliderSpec { QString label; double min, max, step; QString unit; double* field; };
    const QList<SliderSpec> specs = {
        {"Optical Refraction",   0.2, 2.0,  0.02, "",   &prefs_->glass.refraction},
        {"Bezel Edge Width",     4.0, 40.0, 1.0,  "px", &prefs_->glass.bezelWidth},
        {"Chromatic Dispersion", 0.0, 2.0,  0.05, "",   &prefs_->glass.dispersion},
        {"Gaussian Diffusion",   0.0, 14.0, 0.2,  "px", &prefs_->glass.blurRadius},
        {"Specular Rim Light",   0.0, 1.5,  0.05, "",   &prefs_->glass.specular},
        {"Fresnel Reflection",   0.0, 1.5,  0.05, "",   &prefs_->glass.fresnel},
        {"Surface Tint",         0.0, 0.4,  0.01, "",   &prefs_->glass.tintAlpha},
    };

    for (const auto& sp : specs) {
        auto* row = new QHBoxLayout();
        auto* nameLbl = new QLabel(sp.label, ctrl);
        nameLbl->setStyleSheet("font-size: 11px; border: none; background: transparent;");
        auto* valLbl = new QLabel(ctrl);
        valLbl->setStyleSheet("font-family: 'JetBrains Mono', monospace; font-size: 11px; color: #71717A; border: none; background: transparent;");
        valLabels_.append(valLbl);
        row->addWidget(nameLbl);
        row->addStretch();
        row->addWidget(valLbl);
        cLay->addLayout(row);

        auto* sl = new QSlider(Qt::Horizontal, ctrl);
        int imax = static_cast<int>(std::lround((sp.max - sp.min) / sp.step));
        sl->setRange(0, imax);
        sl->setValue(static_cast<int>(std::lround((*sp.field - sp.min) / sp.step)));
        valLbl->setText((sp.step >= 1.0 ? QString::number(*sp.field, 'f', 0) : QString::number(*sp.field, 'f', 2)) + sp.unit);

        connect(sl, &QSlider::valueChanged, this, [this, sp, valLbl](int v) {
            double val = sp.min + v * sp.step;
            *sp.field = val;
            valLbl->setText((sp.step >= 1.0 ? QString::number(val, 'f', 0) : QString::number(val, 'f', 2)) + sp.unit);
            stage_->invalidateGlass();
            if (onChanged_) onChanged_();
        });
        cLay->addWidget(sl);
    }

    cLay->addStretch();
    auto* note = new QLabel("All changes update the Menu Bar, Dock, Control Center, and Window frames system-wide in real time.", ctrl);
    note->setWordWrap(true);
    note->setStyleSheet("font-size: 11px; color: #71717A; border: none; background: transparent;");
    cLay->addWidget(note);

    root->addWidget(stage_, 1);
    root->addWidget(ctrl);
}

void LiquidGlassStudioApp::refreshTheme() {
    stage_->invalidateGlass();
}

// ============================================================================
// 3. TerminalApp (Real POSIX forkpty /bin/bash shell)
// ============================================================================

TerminalApp::TerminalApp(const QString& startDir, QWidget* parent)
    : QWidget(parent) {
    auto* lay = new QVBoxLayout(this);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(0);

    auto* top = new QWidget(this);
    top->setFixedHeight(32);
    top->setStyleSheet("background: rgba(12,12,15,0.92); border-bottom: 1px solid rgba(255,255,255,0.08);");
    auto* tLay = new QHBoxLayout(top);
    tLay->setContentsMargins(10, 0, 10, 0);
    auto* lbl = new QLabel("bash — PTY", top);
    lbl->setStyleSheet("color: #A1A1AA; font-family: 'JetBrains Mono', monospace; font-size: 11px;");
    auto* ctrlCBtn = new QPushButton("Ctrl+C", top);
    auto* clearBtn = new QPushButton("Clear", top);
    auto* xtermBtn = new QPushButton("Launch XTerm", top);
    for (auto* b : {ctrlCBtn, clearBtn, xtermBtn}) {
        b->setStyleSheet("QPushButton { background: rgba(255,255,255,0.08); color: #E4E4E7; border: 1px solid rgba(255,255,255,0.12); border-radius: 5px; padding: 2px 8px; font-size: 11px; }");
    }
    tLay->addWidget(lbl);
    tLay->addStretch();
    tLay->addWidget(ctrlCBtn);
    tLay->addWidget(clearBtn);
    tLay->addWidget(xtermBtn);

    output_ = new QPlainTextEdit(this);
    output_->setReadOnly(true);
    output_->setStyleSheet("background: #09090B; color: #34D399; border: none; font-family: 'JetBrains Mono', monospace; font-size: 12px; padding: 10px;");

    auto* inputRow = new QWidget(this);
    inputRow->setStyleSheet("background: #0E0F12; border-top: 1px solid rgba(255,255,255,0.08);");
    auto* inLay = new QHBoxLayout(inputRow);
    inLay->setContentsMargins(10, 6, 10, 6);
    auto* promptLbl = new QLabel("$", inputRow);
    promptLbl->setStyleSheet("color: #60A5FA; font-family: 'JetBrains Mono', monospace; font-weight: 700;");
    input_ = new QLineEdit(inputRow);
    input_->setPlaceholderText("Run Linux command (ls, uname -a, fastfetch, sudo apt update...)");
    input_->setStyleSheet("background: transparent; color: #F4F4F5; border: none; font-family: 'JetBrains Mono', monospace; font-size: 12px;");
    inLay->addWidget(promptLbl);
    inLay->addWidget(input_, 1);

    lay->addWidget(top);
    lay->addWidget(output_, 1);
    lay->addWidget(inputRow);

    connect(input_, &QLineEdit::returnPressed, this, &TerminalApp::sendInputLine);
    connect(clearBtn, &QPushButton::clicked, output_, &QPlainTextEdit::clear);
    connect(ctrlCBtn, &QPushButton::clicked, this, [this]() {
        if (masterFd_ >= 0) {
            const char sig = 0x03;
            (void)::write(masterFd_, &sig, 1);
        }
    });
    connect(xtermBtn, &QPushButton::clicked, this, [startDir]() {
        QString dir = startDir.isEmpty() ? QDir::homePath() : startDir;
        QProcess::startDetached("xterm", {"-bg", "#09090B", "-fg", "#E4E4E7", "-fa", "JetBrains Mono", "-fs", "11"}, dir);
    });

    startShell(startDir);
}

TerminalApp::~TerminalApp() {
    if (notifier_) notifier_->setEnabled(false);
    if (masterFd_ >= 0) ::close(masterFd_);
    if (childPid_ > 0) {
        ::kill(childPid_, SIGHUP);
        ::waitpid(childPid_, nullptr, WNOHANG);
    }
}

void TerminalApp::startShell(const QString& startDir) {
    struct winsize ws{};
    ws.ws_row = 28;
    ws.ws_col = 92;

    int master = -1;
    pid_t pid = ::forkpty(&master, nullptr, nullptr, &ws);
    if (pid == 0) {
        if (!startDir.isEmpty()) (void)::chdir(startDir.toUtf8().constData());
        else (void)::chdir(QDir::homePath().toUtf8().constData());
        ::setenv("TERM", "xterm-256color", 1);
        ::execl("/bin/bash", "bash", "-l", static_cast<char*>(nullptr));
        _exit(127);
    }
    if (pid > 0 && master >= 0) {
        masterFd_ = master;
        childPid_ = pid;
        int flags = ::fcntl(masterFd_, F_GETFL, 0);
        if (flags >= 0) ::fcntl(masterFd_, F_SETFL, flags | O_NONBLOCK);
        notifier_ = new QSocketNotifier(masterFd_, QSocketNotifier::Read, this);
        connect(notifier_,
                qOverload<QSocketDescriptor, QSocketNotifier::Type>(&QSocketNotifier::activated),
                this,
                [this](QSocketDescriptor, QSocketNotifier::Type) { onPtyReadable(); });
    } else {
        output_->appendPlainText("Failed to open Linux PTY shell.");
    }
}

void TerminalApp::onPtyReadable() {
    if (masterFd_ < 0) return;
    char buf[4096];
    QByteArray total;
    while (true) {
        ssize_t n = ::read(masterFd_, buf, sizeof(buf));
        if (n > 0) total.append(buf, static_cast<int>(n));
        else break;
    }
    if (!total.isEmpty()) appendCleanOutput(total);
}

void TerminalApp::sendInputLine() {
    if (masterFd_ < 0) return;
    QByteArray cmd = input_->text().toUtf8() + "\n";
    (void)::write(masterFd_, cmd.constData(), static_cast<size_t>(cmd.size()));
    input_->clear();
}

void TerminalApp::appendCleanOutput(const QByteArray& raw) {
    QString s = QString::fromUtf8(raw);
    static const QRegularExpression oscRe("\\x1b\\][^\\x07\\x1b]*(\\x07|\\x1b\\\\)");
    static const QRegularExpression ansiRe("\\x1b\\[[0-9;?]*[ -/]*[@-~]");
    s.remove(oscRe);
    s.remove(ansiRe);
    s.replace("\r\n", "\n");
    s.remove('\r');
    output_->moveCursor(QTextCursor::End);
    output_->insertPlainText(s);
    output_->moveCursor(QTextCursor::End);
}

// ============================================================================
// 4. NotesApp (Mousepad)
// ============================================================================

NotesApp::NotesApp(const QString& filePath, QWidget* parent)
    : QWidget(parent) {
    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto* sb = new QWidget(this);
    sb->setFixedWidth(196);
    sb->setStyleSheet("background: rgba(24,24,27,0.45); border-right: 1px solid rgba(255,255,255,0.10);");
    auto* sbLay = new QVBoxLayout(sb);
    sbLay->setContentsMargins(8, 8, 8, 8);
    auto* newBtn = new QPushButton("+ New Note", sb);
    newBtn->setStyleSheet("QPushButton { background: #EAB308; color: #18181B; font-weight: 700; border: none; border-radius: 7px; padding: 6px; }");
    fileList_ = new QListWidget(sb);
    sbLay->addWidget(newBtn);
    sbLay->addWidget(fileList_, 1);

    auto* main = new QWidget(this);
    auto* mLay = new QVBoxLayout(main);
    mLay->setContentsMargins(0, 0, 0, 0);
    auto* bar = new QWidget(main);
    bar->setFixedHeight(36);
    bar->setStyleSheet("border-bottom: 1px solid rgba(255,255,255,0.08);");
    auto* bLay = new QHBoxLayout(bar);
    bLay->setContentsMargins(12, 0, 12, 0);
    statusLabel_ = new QLabel("Mousepad Editor", bar);
    statusLabel_->setStyleSheet("color: #A1A1AA; font-size: 11px;");
    auto* openBtn = new QPushButton("Open...", bar);
    auto* saveBtn = new QPushButton("Save", bar);
    saveBtn->setStyleSheet("QPushButton { background: #3B82F6; color: white; border: none; border-radius: 6px; padding: 4px 12px; font-weight: 600; }");
    bLay->addWidget(statusLabel_);
    bLay->addStretch();
    bLay->addWidget(openBtn);
    bLay->addWidget(saveBtn);

    editor_ = new QPlainTextEdit(main);
    editor_->setStyleSheet("background: transparent; border: none; padding: 16px; font-family: 'JetBrains Mono', monospace; font-size: 12px;");
    mLay->addWidget(bar);
    mLay->addWidget(editor_, 1);

    root->addWidget(sb);
    root->addWidget(main, 1);

    connect(newBtn, &QPushButton::clicked, this, &NotesApp::createNewNote);
    connect(saveBtn, &QPushButton::clicked, this, &NotesApp::saveFile);
    connect(openBtn, &QPushButton::clicked, this, [this]() {
        QString p = QFileDialog::getOpenFileName(this, "Open File", QDir::homePath());
        if (!p.isEmpty()) loadFile(p);
    });
    connect(fileList_, &QListWidget::itemClicked, this, [this](QListWidgetItem* it) {
        loadFile(it->data(Qt::UserRole).toString());
    });

    refreshNotesList();
    if (!filePath.isEmpty()) {
        loadFile(filePath);
    } else if (fileList_->count() > 0) {
        loadFile(fileList_->item(0)->data(Qt::UserRole).toString());
    }
}

void NotesApp::refreshNotesList() {
    fileList_->clear();
    for (const QString& dirPath : {QDir::homePath() + "/Desktop", QDir::homePath() + "/Documents"}) {
        QDir d(dirPath);
        for (const QFileInfo& fi : d.entryInfoList({"*.md", "*.txt", "*.glsl", "*.json", "*.sh"}, QDir::Files)) {
            auto* it = new QListWidgetItem(fi.fileName());
            it->setData(Qt::UserRole, fi.absoluteFilePath());
            fileList_->addItem(it);
        }
    }
}

void NotesApp::loadFile(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return;
    currentPath_ = path;
    editor_->setPlainText(QString::fromUtf8(f.readAll()));
    statusLabel_->setText(path);
}

void NotesApp::saveFile() {
    if (currentPath_.isEmpty()) {
        currentPath_ = QDir::homePath() + "/Documents/Note_" + QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss") + ".md";
    }
    QDir().mkpath(QFileInfo(currentPath_).absolutePath());
    QFile f(currentPath_);
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        f.write(editor_->toPlainText().toUtf8());
        statusLabel_->setText("Saved · " + currentPath_);
        refreshNotesList();
    }
}

void NotesApp::createNewNote() {
    bool ok = false;
    QString name = QInputDialog::getText(this, "New Note", "File name:", QLineEdit::Normal, "Untitled.md", &ok);
    if (!ok || name.trimmed().isEmpty()) return;
    QString p = QDir::homePath() + "/Documents/" + name.trimmed();
    QDir().mkpath(QDir::homePath() + "/Documents");
    QFile f(p);
    if (f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        f.write("# " + name.trimmed().toUtf8() + "\n\n");
    }
    refreshNotesList();
    loadFile(p);
}

// ============================================================================
// 5. CalculatorApp (Exact screenshot 3 match)
// ============================================================================

CalculatorApp::CalculatorApp(QWidget* parent)
    : QWidget(parent) {
    setFocusPolicy(Qt::StrongFocus);
    setStyleSheet("background: #1C1C1E; color: white;");
    auto* lay = new QVBoxLayout(this);
    lay->setContentsMargins(14, 14, 14, 14);
    lay->setSpacing(10);

    exprLabel_ = new QLabel("", this);
    exprLabel_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    exprLabel_->setStyleSheet("color: #A1A1AA; font-size: 13px; background: transparent;");
    mainLabel_ = new QLabel("0", this);
    mainLabel_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    mainLabel_->setStyleSheet("color: #FFFFFF; font-size: 40px; font-weight: 400; background: transparent;");
    lay->addWidget(exprLabel_);
    lay->addWidget(mainLabel_);

    auto* grid = new QGridLayout();
    grid->setSpacing(9);

    auto makeBtn = [&](const QString& txt, const QString& bg, const QString& hover, const QString& fg = "#FFFFFF") {
        auto* b = new QPushButton(txt, this);
        b->setMinimumHeight(46);
        b->setCursor(Qt::PointingHandCursor);
        b->setStyleSheet(QString(
            "QPushButton { background: %1; color: %3; border: none; border-radius: 23px; font-size: 18px; font-weight: 500; }"
            "QPushButton:hover { background: %2; }"
        ).arg(bg, hover, fg));
        return b;
    };

    struct KeyDef { int r, c, rs, cs; QString label; QString kind; };
    const QList<KeyDef> keys = {
        {0, 0, 1, 1, "AC", "top"}, {0, 1, 1, 1, "±", "top"}, {0, 2, 1, 1, "%", "top"}, {0, 3, 1, 1, "÷", "op"},
        {1, 0, 1, 1, "7", "num"},  {1, 1, 1, 1, "8", "num"}, {1, 2, 1, 1, "9", "num"}, {1, 3, 1, 1, "×", "op"},
        {2, 0, 1, 1, "4", "num"},  {2, 1, 1, 1, "5", "num"}, {2, 2, 1, 1, "6", "num"}, {2, 3, 1, 1, "−", "op"},
        {3, 0, 1, 1, "1", "num"},  {3, 1, 1, 1, "2", "num"}, {3, 2, 1, 1, "3", "num"}, {3, 3, 1, 1, "+", "op"},
        {4, 0, 1, 2, "0", "num"},  {4, 2, 1, 1, ".", "num"}, {4, 3, 1, 1, "=", "op"}
    };

    for (const auto& k : keys) {
        QString bg = "#3A3A3C", hov = "#52525B";
        if (k.kind == "top") { bg = "#636366"; hov = "#71717A"; }
        else if (k.kind == "op") { bg = "#FF9F0A"; hov = "#FFB340"; }
        auto* btn = makeBtn(k.label, bg, hov);
        if (k.label == "0") {
            btn->setStyleSheet(
                "QPushButton { background: #3A3A3C; color: #FFFFFF; border: none; border-radius: 23px; font-size: 18px; font-weight: 500; text-align: left; padding-left: 20px; }"
                "QPushButton:hover { background: #52525B; }"
            );
        }
        grid->addWidget(btn, k.r, k.c, k.rs, k.cs);
        connect(btn, &QPushButton::clicked, this, [this, lbl = k.label]() {
            if (lbl >= "0" && lbl <= "9") pressDigit(lbl);
            else if (lbl == ".") pressDot();
            else if (lbl == "AC") pressClear();
            else if (lbl == "±") pressSign();
            else if (lbl == "%") pressPercent();
            else if (lbl == "=") pressEquals();
            else pressOp(lbl);
        });
    }
    lay->addLayout(grid, 1);
}

void CalculatorApp::keyPressEvent(QKeyEvent* e) {
    QString t = e->text();
    if (t >= "0" && t <= "9") pressDigit(t);
    else if (t == ".") pressDot();
    else if (t == "+") pressOp("+");
    else if (t == "-") pressOp("−");
    else if (t == "*") pressOp("×");
    else if (t == "/") pressOp("÷");
    else if (t == "%") pressPercent();
    else if (e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter || t == "=") pressEquals();
    else if (e->key() == Qt::Key_Escape) pressClear();
    else if (e->key() == Qt::Key_Backspace && !resetNext_) {
        if (current_.size() > 1) current_.chop(1);
        else current_ = "0";
        updateDisplay();
    }
}

void CalculatorApp::pressDigit(const QString& d) {
    if (resetNext_ || current_ == "0") {
        current_ = d;
        resetNext_ = false;
    } else if (current_.size() < 14) {
        current_ += d;
    }
    updateDisplay();
}

void CalculatorApp::pressDot() {
    if (resetNext_) {
        current_ = "0.";
        resetNext_ = false;
    } else if (!current_.contains('.')) {
        current_ += ".";
    }
    updateDisplay();
}

void CalculatorApp::pressOp(const QString& op) {
    if (!pendingOp_.isEmpty() && !resetNext_) pressEquals();
    stored_ = current_.toDouble();
    pendingOp_ = op;
    resetNext_ = true;
    exprLabel_->setText(QString::number(stored_, 'g', 10) + " " + op);
}

void CalculatorApp::pressEquals() {
    if (pendingOp_.isEmpty()) return;
    double rhs = current_.toDouble();
    double res = stored_;
    if (pendingOp_ == "+") res = stored_ + rhs;
    else if (pendingOp_ == "−") res = stored_ - rhs;
    else if (pendingOp_ == "×") res = stored_ * rhs;
    else if (pendingOp_ == "÷") res = (rhs == 0.0) ? 0.0 : stored_ / rhs;
    exprLabel_->setText(QString("%1 %2 %3 =").arg(QString::number(stored_, 'g', 10), pendingOp_, QString::number(rhs, 'g', 10)));
    current_ = QString::number(res, 'g', 12);
    pendingOp_.clear();
    resetNext_ = true;
    updateDisplay();
}

void CalculatorApp::pressClear() {
    current_ = "0";
    stored_ = 0.0;
    pendingOp_.clear();
    resetNext_ = false;
    exprLabel_->clear();
    updateDisplay();
}

void CalculatorApp::pressSign() {
    if (current_ == "0") return;
    if (current_.startsWith('-')) current_.remove(0, 1);
    else current_.prepend('-');
    updateDisplay();
}

void CalculatorApp::pressPercent() {
    current_ = QString::number(current_.toDouble() / 100.0, 'g', 12);
    updateDisplay();
}

void CalculatorApp::updateDisplay() {
    mainLabel_->setText(current_);
}

// ============================================================================
// 6. PhotosApp (gThumb & Ristretto Image Viewer)
// ============================================================================

PhotosApp::PhotosApp(
    const QString& initialPath,
    DesktopCustomization* prefs,
    WallpaperRenderer* wallpaperRenderer,
    std::function<void()> onWallpaperChanged,
    QWidget* parent
)
    : QWidget(parent)
    , prefs_(prefs)
    , wallpaperRenderer_(wallpaperRenderer)
    , onWallpaperChanged_(std::move(onWallpaperChanged)) {
    auto* lay = new QVBoxLayout(this);
    lay->setContentsMargins(12, 12, 12, 12);
    lay->setSpacing(10);

    auto* top = new QHBoxLayout();
    caption_ = new QLabel("Gallery", this);
    caption_->setStyleSheet("font-weight: 600; font-size: 13px;");
    auto* setWpBtn = new QPushButton("Set Desktop Wallpaper", this);
    setWpBtn->setStyleSheet("QPushButton { background: #3B82F6; color: white; border: none; border-radius: 7px; padding: 5px 12px; font-weight: 600; }");
    top->addWidget(caption_);
    top->addStretch();
    top->addWidget(setWpBtn);

    preview_ = new QLabel(this);
    preview_->setAlignment(Qt::AlignCenter);
    preview_->setMinimumHeight(230);
    preview_->setStyleSheet("background: rgba(0,0,0,0.28); border-radius: 12px;");

    grid_ = new QListWidget(this);
    grid_->setFlow(QListView::LeftToRight);
    grid_->setFixedHeight(92);
    grid_->setIconSize(QSize(96, 60));
    grid_->setSpacing(6);

    lay->addLayout(top);
    lay->addWidget(preview_, 1);
    lay->addWidget(grid_);

    loadGallery();

    connect(grid_, &QListWidget::currentRowChanged, this, &PhotosApp::selectEntry);
    connect(setWpBtn, &QPushButton::clicked, this, [this]() {
        if (!prefs_ || selectedIdx_ < 0 || selectedIdx_ >= items_.size()) return;
        const auto& e = items_[selectedIdx_];
        if (e.isProcedural) {
            prefs_->wallpaper = e.wpId;
        } else {
            prefs_->wallpaper = WallpaperId::Custom;
            prefs_->customWallpaperPath = e.filePath;
        }
        prefs_->save();
        if (onWallpaperChanged_) onWallpaperChanged_();
    });

    if (!initialPath.isEmpty()) showImageFile(initialPath);
    else if (grid_->count() > 0) grid_->setCurrentRow(0);
}

void PhotosApp::loadGallery() {
    items_.clear();
    grid_->clear();

    for (const auto& wp : WallpaperRenderer::presets()) {
        PhotoEntry pe;
        pe.title = wp.name;
        pe.subtitle = wp.subtitle;
        pe.isProcedural = true;
        pe.wpId = wp.id;
        items_.append(pe);

        QImage thumb = wallpaperRenderer_->renderPreview(QSize(160, 100), wp.id);
        grid_->addItem(new QListWidgetItem(QIcon(QPixmap::fromImage(thumb)), wp.name));
    }

    for (const QString& dirPath : {QDir::homePath() + "/Pictures", QDir::homePath() + "/Desktop"}) {
        QDir d(dirPath);
        for (const QFileInfo& fi : d.entryInfoList({"*.png", "*.jpg", "*.jpeg", "*.webp"}, QDir::Files)) {
            PhotoEntry pe;
            pe.title = fi.fileName();
            pe.subtitle = fi.absoluteFilePath();
            pe.isProcedural = false;
            pe.filePath = fi.absoluteFilePath();
            items_.append(pe);
            grid_->addItem(new QListWidgetItem(QIcon(QPixmap(fi.absoluteFilePath()).scaled(160, 100, Qt::KeepAspectRatioByExpanding)), fi.fileName()));
        }
    }
}

void PhotosApp::showImageFile(const QString& path) {
    for (int i = 0; i < items_.size(); ++i) {
        if (items_[i].filePath == path) {
            grid_->setCurrentRow(i);
            return;
        }
    }
    PhotoEntry pe;
    pe.title = QFileInfo(path).fileName();
    pe.subtitle = path;
    pe.isProcedural = false;
    pe.filePath = path;
    items_.prepend(pe);
    grid_->insertItem(0, new QListWidgetItem(QIcon(QPixmap(path).scaled(160, 100, Qt::KeepAspectRatio)), pe.title));
    grid_->setCurrentRow(0);
}

void PhotosApp::selectEntry(int row) {
    if (row < 0 || row >= items_.size()) return;
    selectedIdx_ = row;
    const auto& e = items_[row];
    caption_->setText(e.title + " — " + e.subtitle);
    if (e.isProcedural) {
        QImage big = wallpaperRenderer_->renderPreview(QSize(640, 360), e.wpId);
        preview_->setPixmap(QPixmap::fromImage(big).scaled(560, 300, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    } else {
        preview_->setPixmap(QPixmap(e.filePath).scaled(560, 300, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
}

// ============================================================================
// 7. MusicApp (Strawberry), MessagesApp (Element), MailApp (Thunderbird)
// ============================================================================

MusicApp::MusicApp(QWidget* parent) : QWidget(parent) {
    auto* lay = new QVBoxLayout(this);
    lay->setContentsMargins(20, 20, 20, 20);
    lay->setSpacing(12);

    QDir md(QDir::homePath() + "/Music");
    for (const QFileInfo& fi : md.entryInfoList({"*.mp3", "*.wav", "*.ogg", "*.flac", "*.m4a"}, QDir::Files)) {
        tracks_.append({fi.completeBaseName(), "Local Music Folder", "--:--", fi.absoluteFilePath(), 440});
    }
    if (tracks_.isEmpty()) {
        tracks_ = {
            {"Kyoto Bamboo Rain", "Sanctuary Acoustic", "3:42", "", 220},
            {"Liquid Refraction", "Tahoe Ambient",      "4:15", "", 294},
            {"Sonoma Mist",       "Sierra Horizon",     "3:08", "", 329},
        };
    }

    auto* hdr = new QHBoxLayout();
    auto* art = new QLabel("♫", this);
    art->setFixedSize(72, 72);
    art->setAlignment(Qt::AlignCenter);
    art->setStyleSheet("background: qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #FB7185, stop:1 #E11D48); border-radius: 14px; color: white; font-size: 28px; font-weight: 700;");
    auto* infoCol = new QVBoxLayout();
    titleLabel_ = new QLabel(tracks_[0].title, this);
    titleLabel_->setStyleSheet("font-size: 16px; font-weight: 700;");
    subLabel_ = new QLabel(tracks_[0].artist, this);
    subLabel_->setStyleSheet("font-size: 12px; color: #A1A1AA;");
    stateLabel_ = new QLabel("Ready · " + tracks_[0].duration, this);
    stateLabel_->setStyleSheet("font-size: 11px; color: #FB7185;");
    infoCol->addWidget(titleLabel_);
    infoCol->addWidget(subLabel_);
    infoCol->addWidget(stateLabel_);
    hdr->addWidget(art);
    hdr->addSpacing(12);
    hdr->addLayout(infoCol, 1);

    list_ = new QListWidget(this);
    for (const auto& t : tracks_) list_->addItem(t.title + "  —  " + t.duration);
    list_->setCurrentRow(0);

    auto* ctrl = new QHBoxLayout();
    auto* prevBtn = new QPushButton("⏮", this);
    playBtn_ = new QPushButton("▶", this);
    playBtn_->setFixedSize(48, 48);
    playBtn_->setStyleSheet("QPushButton { background: #E11D48; color: white; border: none; border-radius: 24px; font-size: 18px; }");
    auto* nextBtn = new QPushButton("⏭", this);
    ctrl->addStretch();
    ctrl->addWidget(prevBtn);
    ctrl->addSpacing(12);
    ctrl->addWidget(playBtn_);
    ctrl->addSpacing(12);
    ctrl->addWidget(nextBtn);
    ctrl->addStretch();

    lay->addLayout(hdr);
    lay->addWidget(list_, 1);
    lay->addLayout(ctrl);

    connect(list_, &QListWidget::currentRowChanged, this, &MusicApp::selectTrack);
    connect(playBtn_, &QPushButton::clicked, this, &MusicApp::togglePlay);
    connect(prevBtn, &QPushButton::clicked, this, [this]() {
        selectTrack((currentIdx_ - 1 + tracks_.size()) % tracks_.size());
    });
    connect(nextBtn, &QPushButton::clicked, this, [this]() {
        selectTrack((currentIdx_ + 1) % tracks_.size());
    });
}

MusicApp::~MusicApp() {
    stopAudio();
}

void MusicApp::selectTrack(int idx) {
    if (idx < 0 || idx >= tracks_.size()) return;
    stopAudio();
    currentIdx_ = idx;
    titleLabel_->setText(tracks_[idx].title);
    subLabel_->setText(tracks_[idx].artist);
    stateLabel_->setText("Ready · " + tracks_[idx].duration);
    playBtn_->setText("▶");
}

void MusicApp::togglePlay() {
    if (playing_) {
        stopAudio();
        return;
    }
    const auto& t = tracks_[currentIdx_];
    if (!t.filePath.isEmpty()) {
        QProcess::startDetached("aplay", {t.filePath}, QString(), &playerPid_);
    } else {
        QProcess::startDetached("speaker-test", {"-t", "sine", "-f", QString::number(t.freq), "-l", "1"}, QString(), &playerPid_);
    }
    playing_ = true;
    playBtn_->setText("⏸");
    stateLabel_->setText("Playing · ALSA / PipeWire");
}

void MusicApp::stopAudio() {
    if (playerPid_ > 0) {
        ::kill(static_cast<pid_t>(playerPid_), SIGTERM);
        playerPid_ = 0;
    }
    playing_ = false;
    if (playBtn_) playBtn_->setText("▶");
    if (stateLabel_ && currentIdx_ < tracks_.size()) stateLabel_->setText("Ready · " + tracks_[currentIdx_].duration);
}

MessagesApp::MessagesApp(QWidget* parent) : QWidget(parent) {
    auto* lay = new QVBoxLayout(this);
    lay->setContentsMargins(0, 0, 0, 0);
    auto* hdr = new QLabel("  Element · Local Workspace Notes", this);
    hdr->setFixedHeight(36);
    hdr->setStyleSheet("border-bottom: 1px solid rgba(255,255,255,0.10); font-weight: 600;");
    auto* hist = new QListWidget(this);
    hist->setSpacing(6);
    hist->addItem("Y. Bouane: Try dragging the Regular Glass pill over Crimson Obsidian curves!");
    hist->addItem("Chapri OS: Native C++20 Qt6 shell + real Linux bash PTY running locally.");
    auto* form = new QHBoxLayout();
    form->setContentsMargins(10, 8, 10, 10);
    auto* inp = new QLineEdit(this);
    inp->setPlaceholderText("Message Element...");
    auto* send = new QPushButton("Send", this);
    send->setStyleSheet("QPushButton { background: #3B82F6; color: white; border: none; border-radius: 12px; padding: 6px 14px; }");
    form->addWidget(inp, 1);
    form->addWidget(send);
    lay->addWidget(hdr);
    lay->addWidget(hist, 1);
    lay->addLayout(form);
    connect(send, &QPushButton::clicked, this, [hist, inp]() {
        if (!inp->text().trimmed().isEmpty()) {
            hist->addItem("You: " + inp->text().trimmed());
            inp->clear();
        }
    });
    connect(inp, &QLineEdit::returnPressed, send, &QPushButton::click);
}

MailApp::MailApp(QWidget* parent) : QWidget(parent) {
    auto* lay = new QHBoxLayout(this);
    lay->setContentsMargins(0, 0, 0, 0);
    auto* list = new QListWidget(this);
    list->setFixedWidth(230);
    list->setStyleSheet("border-right: 1px solid rgba(255,255,255,0.10);");
    list->addItem("Chapri OS · Native C++20 Qt6 Shell");
    list->addItem("Liquid Glass · Optical Refraction Notes");
    auto* body = new QPlainTextEdit(this);
    body->setReadOnly(true);
    body->setStyleSheet("border: none; padding: 16px;");
    const QStringList bodies = {
        "Subject: Chapri OS Debian Workstation\nFrom: system@chapri-os.local\n\n"
        "Your desktop runs natively in C++20 & Qt6 (chapri-shell) atop Debian Linux, Openbox, PipeWire, and X11 libinput.",
        "Subject: Liquid Glass Optical Pipeline\nFrom: shaders@chapri-os.local\n\n"
        "Meniscus SDF refraction, RGB chromatic dispersion, Fresnel rim lighting, and Gaussian blur run natively across all windows and panels."
    };
    body->setPlainText(bodies[0]);
    connect(list, &QListWidget::currentRowChanged, this, [body, bodies](int r) {
        if (r >= 0 && r < bodies.size()) body->setPlainText(bodies[r]);
    });
    lay->addWidget(list);
    lay->addWidget(body, 1);
}

// ============================================================================
// 8. SettingsApp (Linux Settings with Customize, Wallpaper, Drivers, APT, Monitor)
// ============================================================================

SettingsApp::SettingsApp(
    const QString& initialSection,
    SysInfoReader* reader,
    DesktopCustomization* prefs,
    WallpaperRenderer* wallpaperRenderer,
    std::function<void()> onChanged,
    std::function<void()> onLockScreen,
    QWidget* parent
)
    : QWidget(parent)
    , reader_(reader)
    , prefs_(prefs)
    , wallpaperRenderer_(wallpaperRenderer)
    , onChanged_(std::move(onChanged))
    , onLockScreen_(std::move(onLockScreen)) {
    const bool dark = prefs_ ? prefs_->darkMode : true;
    setStyleSheet(commonWidgetCss(dark));

    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // Sidebar
    auto* sb = new QWidget(this);
    sb->setFixedWidth(216);
    sb->setStyleSheet(QString("background: %1; border-right: 1px solid %2;")
        .arg(dark ? "rgba(24,24,27,0.75)" : "rgba(250,250,250,0.85)",
             dark ? "rgba(255,255,255,0.10)" : "rgba(0,0,0,0.08)"));
    auto* sbLay = new QVBoxLayout(sb);
    sbLay->setContentsMargins(10, 10, 10, 10);
    sbLay->setSpacing(6);

    sidebarSearch_ = new QLineEdit(sb);
    sidebarSearch_->setPlaceholderText("Search");
    sbLay->addWidget(sidebarSearch_);

    SystemTelemetry tel = reader_ ? reader_->readTelemetry() : SystemTelemetry{};
    auto* userRow = new QWidget(sb);
    userRow->setStyleSheet("border: none; background: transparent;");
    auto* urLay = new QHBoxLayout(userRow);
    urLay->setContentsMargins(4, 4, 4, 6);
    auto* avatar = new QLabel(tel.username.left(1).toUpper(), userRow);
    avatar->setFixedSize(32, 32);
    avatar->setAlignment(Qt::AlignCenter);
    avatar->setStyleSheet("background: qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #0EA5E9, stop:1 #4F46E5); color: white; border-radius: 16px; font-weight: 700;");
    auto* uInfo = new QVBoxLayout();
    auto* uName = new QLabel(tel.username, userRow);
    uName->setStyleSheet("font-weight: 600; font-size: 12px;");
    auto* uSub = new QLabel("Chapri OS · Debian Linux", userRow);
    uSub->setStyleSheet("color: #71717A; font-size: 10px;");
    uInfo->addWidget(uName);
    uInfo->addWidget(uSub);
    urLay->addWidget(avatar);
    urLay->addSpacing(6);
    urLay->addLayout(uInfo, 1);
    sbLay->addWidget(userRow);

    auto* navScroll = new QScrollArea(sb);
    navScroll->setWidgetResizable(true);
    auto* navHost = new QWidget(navScroll);
    auto* navLay = new QVBoxLayout(navHost);
    navLay->setContentsMargins(0, 0, 0, 0);
    navLay->setSpacing(2);
    navScroll->setWidget(navHost);
    sbLay->addWidget(navScroll, 1);

    stack_ = new QStackedWidget(this);

    auto addSection = [&](const QString& id, const QString& label, QWidget* page) {
        auto* wrap = new QScrollArea(stack_);
        wrap->setWidgetResizable(true);
        wrap->setWidget(page);
        int idx = stack_->addWidget(wrap);
        sectionIndex_.insert(id, idx);

        auto* btn = new QPushButton(label, navHost);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setStyleSheet(
            "QPushButton { text-align: left; border: none; background: transparent; padding: 6px 10px; border-radius: 7px; font-size: 12px; }"
            "QPushButton:hover { background: rgba(59,130,246,0.22); }"
        );
        navLay->addWidget(btn);
        navButtons_.append({id, btn});
        connect(btn, &QPushButton::clicked, this, [this, id]() { selectSection(id); });
    };

    auto makePage = [&](const QString& title, const QString& subtitle) -> QPair<QWidget*, QVBoxLayout*> {
        auto* w = new QWidget();
        auto* l = new QVBoxLayout(w);
        l->setContentsMargins(24, 20, 24, 24);
        l->setSpacing(14);
        auto* h = new QLabel(title, w);
        h->setStyleSheet("font-size: 17px; font-weight: 700;");
        auto* s = new QLabel(subtitle, w);
        s->setStyleSheet("font-size: 12px; color: #71717A;");
        l->addWidget(h);
        l->addWidget(s);
        return {w, l};
    };

    // 1. Wi-Fi & Network
    {
        const auto page = makePage("Wi-Fi & Network", "Real Linux network interfaces and active IP configuration");
        QWidget* p = page.first;
        QVBoxLayout* l = page.second;
        l->addWidget(new QLabel("Active Interface: " + tel.wifiName, p));
        l->addWidget(new QLabel("Local IPv4: " + tel.localIp, p));
        l->addWidget(new QLabel("Hostname: " + tel.hostname, p));
        l->addStretch();
        addSection("wifi", "Wi-Fi & Network", p);
    }

    // 2. Sound
    {
        const auto page = makePage("Sound", "PipeWire / ALSA Master Volume Control");
        QWidget* p = page.first;
        QVBoxLayout* l = page.second;
        auto* volLbl = new QLabel("Master Volume: 75%", p);
        auto* volSl = new QSlider(Qt::Horizontal, p);
        volSl->setRange(0, 100);
        volSl->setValue(75);
        connect(volSl, &QSlider::valueChanged, this, [volLbl](int v) {
            volLbl->setText(QString("Master Volume: %1%").arg(v));
            QProcess::startDetached("amixer", {"sset", "Master", QString("%1%").arg(v)});
        });
        auto* testBtn = new QPushButton("Play Test Tone", p);
        connect(testBtn, &QPushButton::clicked, this, []() {
            QProcess::startDetached("speaker-test", {"-t", "sine", "-f", "440", "-l", "1"});
        });
        l->addWidget(volLbl);
        l->addWidget(volSl);
        l->addWidget(testBtn, 0, Qt::AlignLeft);
        l->addStretch();
        addSection("sound", "Sound", p);
    }

    // 3. Displays
    {
        const auto page = makePage("Displays", "X11 / RandR screen mode & brightness controls");
        QWidget* p = page.first;
        QVBoxLayout* l = page.second;
        auto* resCombo = new QComboBox(p);
        resCombo->addItems({"Auto (xrandr --auto)", "1920x1080", "1600x900", "1440x900", "1280x720"});
        auto* applyRes = new QPushButton("Apply Resolution", p);
        connect(applyRes, &QPushButton::clicked, this, [resCombo]() {
            QString txt = resCombo->currentText();
            if (txt.startsWith("Auto")) QProcess::startDetached("xrandr", {"--auto"});
            else QProcess::startDetached("sh", {"-c", "xrandr -s " + txt});
        });
        auto* brLbl = new QLabel("Display Brightness: 100%", p);
        auto* brSl = new QSlider(Qt::Horizontal, p);
        brSl->setRange(35, 100);
        brSl->setValue(100);
        connect(brSl, &QSlider::valueChanged, this, [brLbl](int v) {
            brLbl->setText(QString("Display Brightness: %1%").arg(v));
            QProcess::startDetached("sh", {"-c", QString("xrandr --output $(xrandr --listmonitors | awk 'NR==2{print $NF}') --brightness %1").arg(v / 100.0, 0, 'f', 2)});
        });
        l->addWidget(resCombo);
        l->addWidget(applyRes, 0, Qt::AlignLeft);
        l->addWidget(brLbl);
        l->addWidget(brSl);
        l->addStretch();
        addSection("displays", "Displays", p);
    }

    // 4. Wallpaper
    {
        const auto page = makePage("Wallpaper", "Choose procedural desktop shaders or a local image file");
        QWidget* p = page.first;
        QVBoxLayout* l = page.second;
        auto* grid = new QGridLayout();
        grid->setSpacing(12);
        const auto wps = WallpaperRenderer::presets();
        for (int i = 0; i < wps.size(); ++i) {
            const auto& wp = wps[i];
            auto* card = new QPushButton(p);
            card->setFixedSize(160, 110);
            card->setCursor(Qt::PointingHandCursor);
            QImage prev = wallpaperRenderer_->renderPreview(QSize(148, 76), wp.id);
            card->setIcon(QIcon(QPixmap::fromImage(prev)));
            card->setIconSize(QSize(148, 76));
            card->setText(wp.name);
            connect(card, &QPushButton::clicked, this, [this, wp]() {
                if (!prefs_) return;
                prefs_->wallpaper = wp.id;
                prefs_->save();
                if (onChanged_) onChanged_();
            });
            grid->addWidget(card, i / 3, i % 3);
        }
        auto* customBtn = new QPushButton("Choose Custom Image...", p);
        connect(customBtn, &QPushButton::clicked, this, [this]() {
            QString path = QFileDialog::getOpenFileName(this, "Choose Wallpaper", QDir::homePath(), "Images (*.png *.jpg *.jpeg *.webp)");
            if (!path.isEmpty() && prefs_) {
                prefs_->wallpaper = WallpaperId::Custom;
                prefs_->customWallpaperPath = path;
                prefs_->save();
                if (onChanged_) onChanged_();
            }
        });
        l->addLayout(grid);
        l->addWidget(customBtn, 0, Qt::AlignLeft);
        l->addStretch();
        addSection("wallpaper", "Wallpaper", p);
    }

    // 5. Customize (Dock, Top Bar, Windows, Glass, Buttons)
    {
        const auto page = makePage("Customize", "Tune Dock, Top Bar, Rounded Windows, Blur, and Button Styles");
        QWidget* p = page.first;
        QVBoxLayout* l = page.second;

        // Dock glass type
        auto* dgLbl = new QLabel("Dock Glass Material:", p);
        dgLbl->setStyleSheet("font-weight: 600;");
        l->addWidget(dgLbl);
        auto* dgRow = new QHBoxLayout();
        for (const QString& gn : {"regular", "clear", "frosted", "smoked"}) {
            auto* b = new QPushButton(gn.left(1).toUpper() + gn.mid(1), p);
            connect(b, &QPushButton::clicked, this, [this, gn]() {
                if (!prefs_) return;
                prefs_->dockGlassType = DesktopCustomization::glassTypeFromName(gn);
                prefs_->save();
                if (onChanged_) onChanged_();
            });
            dgRow->addWidget(b);
        }
        l->addLayout(dgRow);

        auto addSlider = [&](const QString& label, int min, int max, int val, const QString& unit, const std::function<void(int)>& setter) {
            auto* row = new QHBoxLayout();
            auto* lb = new QLabel(label, p);
            auto* vl = new QLabel(QString::number(val) + unit, p);
            row->addWidget(lb);
            row->addStretch();
            row->addWidget(vl);
            l->addLayout(row);
            auto* sl = new QSlider(Qt::Horizontal, p);
            sl->setRange(min, max);
            sl->setValue(val);
            connect(sl, &QSlider::valueChanged, this, [this, vl, unit, setter](int v) {
                vl->setText(QString::number(v) + unit);
                setter(v);
                prefs_->save();
                if (onChanged_) onChanged_();
            });
            l->addWidget(sl);
        };

        addSlider("Dock Transparency", 15, 95, prefs_->dockOpacity, "%", [this](int v) { prefs_->dockOpacity = v; });
        addSlider("Dock Corner Radius", 10, 32, prefs_->dockCornerRadius, "px", [this](int v) { prefs_->dockCornerRadius = v; });
        addSlider("Dock Icon Size", 36, 68, prefs_->dockIconSize, "px", [this](int v) { prefs_->dockIconSize = v; });

        auto* magChk = new QCheckBox("Dock Cursor Magnification", p);
        magChk->setChecked(prefs_->dockMagnification);
        connect(magChk, &QCheckBox::toggled, this, [this](bool c) {
            prefs_->dockMagnification = c;
            prefs_->save();
            if (onChanged_) onChanged_();
        });
        l->addWidget(magChk);

        addSlider("Top Bar Height", 24, 38, prefs_->topBarHeight, "px", [this](int v) { prefs_->topBarHeight = v; });
        addSlider("Top Bar Transparency", 15, 95, prefs_->topBarOpacity, "%", [this](int v) { prefs_->topBarOpacity = v; });
        addSlider("Window Corner Radius", 0, 26, prefs_->windowRadius, "px", [this](int v) { prefs_->windowRadius = v; });
        addSlider("Window Opacity", 20, 95, prefs_->windowOpacity, "%", [this](int v) { prefs_->windowOpacity = v; });

        auto* btnRow = new QHBoxLayout();
        auto* leftSide = new QPushButton("Buttons: Left", p);
        auto* rightSide = new QPushButton("Buttons: Right", p);
        auto* trafficBtn = new QPushButton("Traffic", p);
        auto* glassBtn = new QPushButton("Glass", p);
        auto* minBtn = new QPushButton("Minimal", p);
        connect(leftSide, &QPushButton::clicked, this, [this]() { prefs_->windowButtonSide = WindowButtonSide::Left; prefs_->save(); if (onChanged_) onChanged_(); });
        connect(rightSide, &QPushButton::clicked, this, [this]() { prefs_->windowButtonSide = WindowButtonSide::Right; prefs_->save(); if (onChanged_) onChanged_(); });
        connect(trafficBtn, &QPushButton::clicked, this, [this]() { prefs_->windowButtonStyle = WindowButtonStyle::Traffic; prefs_->save(); if (onChanged_) onChanged_(); });
        connect(glassBtn, &QPushButton::clicked, this, [this]() { prefs_->windowButtonStyle = WindowButtonStyle::Glass; prefs_->save(); if (onChanged_) onChanged_(); });
        connect(minBtn, &QPushButton::clicked, this, [this]() { prefs_->windowButtonStyle = WindowButtonStyle::Minimal; prefs_->save(); if (onChanged_) onChanged_(); });
        btnRow->addWidget(leftSide);
        btnRow->addWidget(rightSide);
        btnRow->addWidget(trafficBtn);
        btnRow->addWidget(glassBtn);
        btnRow->addWidget(minBtn);
        l->addLayout(btnRow);

        l->addStretch();
        addSection("customize", "Customize", p);
    }

    // 6. Appearance & Glass
    {
        const auto page = makePage("Appearance & Glass", "Dark / Light mode & global Liquid Glass optical presets");
        QWidget* p = page.first;
        QVBoxLayout* l = page.second;
        auto* darkChk = new QCheckBox("Enable Dark Mode", p);
        darkChk->setChecked(prefs_->darkMode);
        connect(darkChk, &QCheckBox::toggled, this, [this](bool c) {
            prefs_->darkMode = c;
            prefs_->save();
            if (onChanged_) onChanged_();
        });
        l->addWidget(darkChk);
        auto* prRow = new QHBoxLayout();
        for (const auto& gp : {GlassParams::regular(), GlassParams::clear(), GlassParams::frosted()}) {
            auto* b = new QPushButton(gp.preset.left(1).toUpper() + gp.preset.mid(1) + " Glass", p);
            connect(b, &QPushButton::clicked, this, [this, gp]() {
                prefs_->glass = gp;
                prefs_->save();
                if (onChanged_) onChanged_();
            });
            prRow->addWidget(b);
        }
        l->addLayout(prRow);
        l->addStretch();
        addSection("appearance", "Appearance & Glass", p);
    }

    // 7. Lock & Security
    {
        const auto page = makePage("Lock & Security", "Screen lock and session access");
        QWidget* p = page.first;
        QVBoxLayout* l = page.second;
        auto* lockBtn = new QPushButton("Lock Screen Now", p);
        connect(lockBtn, &QPushButton::clicked, this, [this]() {
            if (onLockScreen_) onLockScreen_();
        });
        l->addWidget(lockBtn, 0, Qt::AlignLeft);
        l->addStretch();
        addSection("privacy", "Lock & Security", p);
    }

    // 8. Storage
    {
        const auto page = makePage("Storage", "Real Linux disk capacity on /");
        QWidget* p = page.first;
        QVBoxLayout* l = page.second;
        l->addWidget(new QLabel(QString("Root Filesystem (/): %1 GB used of %2 GB")
            .arg(tel.usedDiskGb, 0, 'f', 1).arg(tel.totalDiskGb, 0, 'f', 1), p));
        auto* bar = new QProgressBar(p);
        bar->setRange(0, 100);
        bar->setValue(tel.totalDiskGb > 0 ? static_cast<int>((tel.usedDiskGb / tel.totalDiskGb) * 100.0) : 12);
        l->addWidget(bar);
        l->addStretch();
        addSection("storage", "Storage", p);
    }

    // 9. Hardware & Drivers (real Linux input test + lsmod + xinput + lspci)
    {
        const auto page = makePage("Hardware & Drivers", "Live X11 mouse/keyboard test and active Debian kernel drivers");
        QWidget* p = page.first;
        QVBoxLayout* l = page.second;
        inputPad_ = new QWidget(p);
        inputPad_->setFixedHeight(96);
        inputPad_->setFocusPolicy(Qt::ClickFocus);
        inputPad_->setMouseTracking(true);
        inputPad_->setStyleSheet("background: rgba(0,0,0,0.28); border: 1px dashed rgba(255,255,255,0.25); border-radius: 10px;");
        inputPad_->installEventFilter(this);
        auto* padLay = new QVBoxLayout(inputPad_);
        mouseReadout_ = new QLabel("Move or click mouse inside box to test libinput/evdev...", inputPad_);
        keyReadout_ = new QLabel("Click box and type any key to verify keyboard...", inputPad_);
        padLay->addWidget(mouseReadout_);
        padLay->addWidget(keyReadout_);
        l->addWidget(inputPad_);

        lsmodView_ = new QPlainTextEdit(p);
        lsmodView_->setReadOnly(true);
        lsmodView_->setFixedHeight(130);
        xinputView_ = new QPlainTextEdit(p);
        xinputView_->setReadOnly(true);
        xinputView_->setFixedHeight(100);
        pciView_ = new QPlainTextEdit(p);
        pciView_->setReadOnly(true);
        pciView_->setFixedHeight(100);
        l->addWidget(new QLabel("Kernel Modules (/proc/modules):", p));
        l->addWidget(lsmodView_);
        l->addWidget(new QLabel("XInput Devices:", p));
        l->addWidget(xinputView_);
        l->addWidget(new QLabel("PCI Devices (lspci):", p));
        l->addWidget(pciView_);
        addSection("drivers", "Hardware & Drivers", p);
    }

    // 10. System Monitor
    {
        const auto page = makePage("System Monitor", "Live /proc/stat CPU, /proc/meminfo RAM, and Linux process table");
        QWidget* p = page.first;
        QVBoxLayout* l = page.second;
        cpuVal_ = new QLabel(p);
        cpuBar_ = new QProgressBar(p);
        memVal_ = new QLabel(p);
        memBar_ = new QProgressBar(p);
        procTable_ = new QTableWidget(p);
        procTable_->setColumnCount(5);
        procTable_->setHorizontalHeaderLabels({"PID", "User", "CPU%", "Memory", "Command"});
        procTable_->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Stretch);
        procTable_->verticalHeader()->hide();
        procTable_->setMinimumHeight(240);
        l->addWidget(cpuVal_);
        l->addWidget(cpuBar_);
        l->addWidget(memVal_);
        l->addWidget(memBar_);
        l->addWidget(procTable_, 1);
        addSection("monitor", "System Monitor", p);
    }

    // 11. APT Software
    {
        const auto page = makePage("APT Software", "Real Debian dpkg & apt-cache package center");
        QWidget* p = page.first;
        QVBoxLayout* l = page.second;
        auto* row = new QHBoxLayout();
        aptSearch_ = new QLineEdit(p);
        aptSearch_->setPlaceholderText("Search Debian packages (e.g. vlc, gimp, htop)...");
        auto* searchBtn = new QPushButton("Search APT", p);
        row->addWidget(aptSearch_, 1);
        row->addWidget(searchBtn);
        aptStatus_ = new QLabel("Showing installed dpkg packages", p);
        aptTable_ = new QTableWidget(p);
        aptTable_->setColumnCount(3);
        aptTable_->setHorizontalHeaderLabels({"Package", "Version", "Description"});
        aptTable_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
        aptTable_->verticalHeader()->hide();
        aptTable_->setMinimumHeight(260);
        connect(searchBtn, &QPushButton::clicked, this, [this]() {
            QString q = aptSearch_->text().trimmed();
            QProcess proc;
            if (q.isEmpty()) proc.start("dpkg-query", {"-W", "-f=${Package}\t${Version}\t${binary:Summary}\n"});
            else proc.start("apt-cache", {"search", q});
            proc.waitForFinished(4000);
            const QStringList lines = QString::fromUtf8(proc.readAllStandardOutput()).split('\n', Qt::SkipEmptyParts);
            const int rowCount = qMin(60, static_cast<int>(lines.size()));
            aptTable_->setRowCount(rowCount);
            for (int r = 0; r < rowCount; ++r) {
                QStringList parts = lines[r].contains('\t') ? lines[r].split('\t') : lines[r].split(" - ");
                aptTable_->setItem(r, 0, new QTableWidgetItem(parts.value(0)));
                aptTable_->setItem(r, 1, new QTableWidgetItem(parts.size() > 2 ? parts.value(1) : "repo"));
                aptTable_->setItem(r, 2, new QTableWidgetItem(parts.size() > 2 ? parts.value(2) : parts.value(1)));
            }
            aptStatus_->setText(QString("Found %1 packages").arg(lines.size()));
        });
        l->addLayout(row);
        l->addWidget(aptStatus_);
        l->addWidget(aptTable_, 1);
        addSection("apt", "APT Software", p);
    }

    // 12. General · About
    {
        const auto page = makePage(tel.prettyOs, "Native C++20 Qt6 Desktop · Real Debian Linux Kernel");
        QWidget* p = page.first;
        QVBoxLayout* l = page.second;
        l->addWidget(new QLabel("Kernel: " + tel.kernel + " (" + tel.arch + ")", p));
        l->addWidget(new QLabel("CPU Cores: " + QString::number(tel.cpuCores), p));
        l->addWidget(new QLabel(QString("Memory: %1 GB").arg(tel.totalMemGb, 0, 'f', 1), p));
        l->addWidget(new QLabel("Compositor: Openbox + Native chapri-shell Optical Glass", p));
        l->addWidget(new QLabel("Uptime: " + tel.uptime, p));
        auto* instBtn = new QPushButton("Install Chapri OS to Disk (Calamares)", p);
        connect(instBtn, &QPushButton::clicked, this, []() {
            QProcess::startDetached("sh", {"-c", "sudo calamares || calamares"});
        });
        l->addWidget(instBtn, 0, Qt::AlignLeft);
        l->addStretch();
        addSection("about", "General · About", p);
    }

    navLay->addStretch();
    root->addWidget(sb);
    root->addWidget(stack_, 1);

    connect(sidebarSearch_, &QLineEdit::textChanged, this, [this](const QString& txt) {
        QString q = txt.trimmed().toLower();
        for (const auto& pair : navButtons_) {
            pair.second->setVisible(q.isEmpty() || pair.second->text().toLower().contains(q));
        }
    });

    liveTimer_ = new QTimer(this);
    connect(liveTimer_, &QTimer::timeout, this, &SettingsApp::refreshLiveSystemPanels);
    liveTimer_->start(2500);
    refreshLiveSystemPanels();

    selectSection(initialSection.isEmpty() ? "wallpaper" : initialSection);
}

void SettingsApp::selectSection(const QString& id) {
    int idx = sectionIndex_.value(id, 0);
    stack_->setCurrentIndex(idx);
    for (const auto& pair : navButtons_) {
        bool active = (pair.first == id);
        pair.second->setStyleSheet(QString(
            "QPushButton { text-align: left; border: none; background: %1; color: %2; padding: 6px 10px; border-radius: 7px; font-size: 12px; font-weight: %3; }"
            "QPushButton:hover { background: rgba(59,130,246,0.35); }"
        ).arg(active ? "#3B82F6" : "transparent",
              active ? "#FFFFFF" : (prefs_ && !prefs_->darkMode ? "#18181B" : "#E4E4E7"),
              active ? "600" : "500"));
    }
}

void SettingsApp::refreshLiveSystemPanels() {
    if (!reader_) return;
    SystemTelemetry t = reader_->readTelemetry();
    if (cpuBar_) cpuBar_->setValue(t.cpuPercent);
    if (cpuVal_) cpuVal_->setText(QString("CPU Usage: %1% (%2 cores)").arg(t.cpuPercent).arg(t.cpuCores));
    if (memBar_) {
        int mp = t.totalMemGb > 0 ? static_cast<int>((t.usedMemGb / t.totalMemGb) * 100.0) : 0;
        memBar_->setValue(mp);
    }
    if (memVal_) memVal_->setText(QString("RAM: %1 / %2 GB").arg(t.usedMemGb, 0, 'f', 1).arg(t.totalMemGb, 0, 'f', 1));
    if (procTable_) {
        auto procs = reader_->readProcesses(25);
        procTable_->setRowCount(procs.size());
        for (int i = 0; i < procs.size(); ++i) {
            procTable_->setItem(i, 0, new QTableWidgetItem(QString::number(procs[i].pid)));
            procTable_->setItem(i, 1, new QTableWidgetItem(procs[i].user));
            procTable_->setItem(i, 2, new QTableWidgetItem(QString::number(procs[i].cpuPercent, 'f', 1)));
            procTable_->setItem(i, 3, new QTableWidgetItem(procs[i].memText));
            procTable_->setItem(i, 4, new QTableWidgetItem(procs[i].name));
        }
    }
    if (lsmodView_ && lsmodView_->toPlainText().isEmpty()) {
        lsmodView_->setPlainText(reader_->readKernelModules().left(6000));
        QProcess xi;
        xi.start("xinput", {"list", "--short"});
        if (xi.waitForFinished(800)) xinputView_->setPlainText(QString::fromUtf8(xi.readAllStandardOutput()));
        QProcess lp;
        lp.start("lspci", {});
        if (lp.waitForFinished(800)) pciView_->setPlainText(QString::fromUtf8(lp.readAllStandardOutput()));
    }
}

bool SettingsApp::eventFilter(QObject* watched, QEvent* event) {
    if (watched == inputPad_) {
        if (event->type() == QEvent::MouseMove) {
            auto* me = static_cast<QMouseEvent*>(event);
            const QPoint mp = me->position().toPoint();
            mouseReadout_->setText(QString("Mouse X=%1 Y=%2").arg(mp.x()).arg(mp.y()));
        } else if (event->type() == QEvent::MouseButtonPress) {
            auto* me = static_cast<QMouseEvent*>(event);
            const QPoint mp = me->position().toPoint();
            mouseReadout_->setText(QString("Mouse Click button=%1 at (%2,%3)")
                .arg(static_cast<int>(me->button())).arg(mp.x()).arg(mp.y()));
        } else if (event->type() == QEvent::KeyPress) {
            auto* ke = static_cast<QKeyEvent*>(event);
            keyReadout_->setText(QString("Key pressed: %1 (code 0x%2)")
                .arg(ke->text().isEmpty() ? QString("<special>") : ke->text())
                .arg(ke->key(), 0, 16));
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}

} // namespace chapri
