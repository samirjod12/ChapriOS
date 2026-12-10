#include "Apps.h"

#include <QApplication>
#include <QComboBox>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QKeyEvent>
#include <QListWidget>
#include <QMessageBox>
#include <QMouseEvent>
#include <QProcess>
#include <QPushButton>
#include <QRegularExpression>
#include <QSlider>
#include <QSplitter>
#include <QTabWidget>
#include <QTextCursor>
#include <QToolBar>
#include <QVBoxLayout>

#include <cstdlib>
#include <fcntl.h>
#include <pty.h>
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>

namespace chapri {

namespace {

QString stripAnsiCodes(const QString& input) {
    QString out = input;
    static const QRegularExpression oscRe(R"(\x1B\][^\x07\x1B]*(\x07|\x1B\\))");
    static const QRegularExpression csiRe(R"(\x1B\[[0-9;?]*[ -/]*[@-~])");
    static const QRegularExpression singleRe(R"(\x1B[@-Z\\-_])");
    out.remove(oscRe);
    out.remove(csiRe);
    out.remove(singleRe);
    out.replace("\r\n", "\n");
    out.remove('\r');
    return out;
}

} // namespace

// ============================================================================
// FilesWindow (Real Linux Filesystem Explorer)
// ============================================================================
FilesWindow::FilesWindow(
    std::function<void(const QString&)> openInEditor,
    std::function<void(const QString&)> openTerminalAt,
    QWidget* parent
)
    : QMainWindow(parent),
      openInEditor_(std::move(openInEditor)),
      openTerminalAt_(std::move(openTerminalAt)) {
    setWindowTitle("Files — Chapri OS");
    resize(860, 540);

    auto* central = new QWidget(this);
    auto* mainLayout = new QVBoxLayout(central);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(8);

    auto* toolbar = new QHBoxLayout();
    pathEdit_ = new QLineEdit(QDir::homePath(), this);
    pathEdit_->setFont(QFont("JetBrains Mono", 10));
    auto* goBtn = new QPushButton("Go", this);
    auto* mkdirBtn = new QPushButton("+ Folder", this);
    auto* touchBtn = new QPushButton("+ File", this);
    auto* termBtn = new QPushButton("Terminal Here", this);
    auto* delBtn = new QPushButton("Delete", this);

    toolbar->addWidget(pathEdit_, 1);
    toolbar->addWidget(goBtn);
    toolbar->addWidget(mkdirBtn);
    toolbar->addWidget(touchBtn);
    toolbar->addWidget(termBtn);
    toolbar->addWidget(delBtn);
    mainLayout->addLayout(toolbar);

    auto* splitter = new QSplitter(Qt::Horizontal, this);

    auto* sidebar = new QListWidget(this);
    sidebar->setMaximumWidth(190);
    const QList<QPair<QString, QString>> places = {
        {"Home (" + QDir::home().dirName() + ")", QDir::homePath()},
        {"Desktop", QDir::homePath() + "/Desktop"},
        {"Documents", QDir::homePath() + "/Documents"},
        {"Workspace", QDir::homePath() + "/Workspace"},
        {"Filesystem (/)", "/"},
        {"System Config (/etc)", "/etc"},
        {"Devices (/dev)", "/dev"},
        {"Binaries (/usr/bin)", "/usr/bin"}
    };
    for (const auto& p : places) {
        auto* item = new QListWidgetItem(p.first, sidebar);
        item->setData(Qt::UserRole, p.second);
    }

    model_ = new QFileSystemModel(this);
    model_->setFilter(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden);
    model_->setRootPath("/");

    tree_ = new QTreeView(this);
    tree_->setModel(model_);
    tree_->setSortingEnabled(true);
    tree_->sortByColumn(0, Qt::AscendingOrder);
    tree_->setColumnWidth(0, 280);

    splitter->addWidget(sidebar);
    splitter->addWidget(tree_);
    splitter->setStretchFactor(1, 1);
    mainLayout->addWidget(splitter, 1);
    setCentralWidget(central);

    navigateTo(QDir::homePath());

    connect(goBtn, &QPushButton::clicked, this, [this]() { navigateTo(pathEdit_->text()); });
    connect(pathEdit_, &QLineEdit::returnPressed, this, [this]() { navigateTo(pathEdit_->text()); });
    connect(sidebar, &QListWidget::itemClicked, this, [this](QListWidgetItem* item) {
        navigateTo(item->data(Qt::UserRole).toString());
    });

    connect(tree_, &QTreeView::doubleClicked, this, [this](const QModelIndex& idx) {
        const QString p = model_->filePath(idx);
        QFileInfo fi(p);
        if (fi.isDir()) {
            navigateTo(p);
        } else if (openInEditor_) {
            openInEditor_(p);
        }
    });

    connect(mkdirBtn, &QPushButton::clicked, this, [this]() {
        bool ok = false;
        const QString name = QInputDialog::getText(this, "New Folder", "Folder name:", QLineEdit::Normal, "new-folder", &ok);
        if (ok && !name.trimmed().isEmpty()) {
            QDir(pathEdit_->text()).mkdir(name.trimmed());
        }
    });

    connect(touchBtn, &QPushButton::clicked, this, [this]() {
        bool ok = false;
        const QString name = QInputDialog::getText(this, "New File", "File name:", QLineEdit::Normal, "notes.txt", &ok);
        if (ok && !name.trimmed().isEmpty()) {
            const QString full = QDir(pathEdit_->text()).filePath(name.trimmed());
            QFile f(full);
            if (f.open(QIODevice::WriteOnly)) {
                f.close();
                if (openInEditor_) openInEditor_(full);
            }
        }
    });

    connect(termBtn, &QPushButton::clicked, this, [this]() {
        if (openTerminalAt_) openTerminalAt_(pathEdit_->text());
    });

    connect(delBtn, &QPushButton::clicked, this, [this]() {
        const QModelIndex idx = tree_->currentIndex();
        if (!idx.isValid()) return;
        const QString target = model_->filePath(idx);
        if (QMessageBox::question(this, "Delete", "Delete " + target + "?") == QMessageBox::Yes) {
            QFileInfo fi(target);
            if (fi.isDir()) {
                QDir(target).removeRecursively();
            } else {
                QFile::remove(target);
            }
        }
    });
}

void FilesWindow::navigateTo(const QString& path) {
    QDir dir(path);
    if (!dir.exists()) return;
    const QString abs = dir.absolutePath();
    pathEdit_->setText(abs);
    tree_->setRootIndex(model_->index(abs));
}

// ============================================================================
// TerminalWindow (Real Linux POSIX PTY /bin/bash Shell)
// ============================================================================
TerminalWindow::TerminalWindow(const QString& startDir, QWidget* parent)
    : QMainWindow(parent) {
    setWindowTitle("Terminal — /bin/bash (Chapri OS)");
    resize(780, 480);

    auto* central = new QWidget(this);
    auto* layout = new QVBoxLayout(central);
    layout->setContentsMargins(10, 10, 10, 10);
    layout->setSpacing(6);

    auto* topRow = new QHBoxLayout();
    auto* label = new QLabel("REAL DEBIAN BASH SHELL (PTY)", this);
    label->setStyleSheet("font-family: 'JetBrains Mono', monospace; font-size: 11px; color: #9aa5b1;");
    auto* xtermBtn = new QPushButton("Open xterm", this);
    auto* ctrlCBtn = new QPushButton("Ctrl+C", this);
    auto* clearBtn = new QPushButton("Clear", this);
    topRow->addWidget(label, 1);
    topRow->addWidget(ctrlCBtn);
    topRow->addWidget(clearBtn);
    topRow->addWidget(xtermBtn);
    layout->addLayout(topRow);

    output_ = new QPlainTextEdit(this);
    output_->setReadOnly(true);
    output_->setFont(QFont("JetBrains Mono", 10));
    output_->setStyleSheet("background-color: #08090a; color: #e4e7eb; padding: 8px;");
    layout->addWidget(output_, 1);

    auto* inputRow = new QHBoxLayout();
    auto* prompt = new QLabel("$", this);
    prompt->setFont(QFont("JetBrains Mono", 11, QFont::Bold));
    input_ = new QLineEdit(this);
    input_->setFont(QFont("JetBrains Mono", 10));
    input_->setPlaceholderText("Enter Linux command (uname -a, ls, sudo, dpkg -l, apt...)");
    auto* runBtn = new QPushButton("Run", this);
    runBtn->setObjectName("PrimaryBtn");
    inputRow->addWidget(prompt);
    inputRow->addWidget(input_, 1);
    inputRow->addWidget(runBtn);
    layout->addLayout(inputRow);

    setCentralWidget(central);

    connect(input_, &QLineEdit::returnPressed, this, &TerminalWindow::sendInputLine);
    connect(runBtn, &QPushButton::clicked, this, &TerminalWindow::sendInputLine);
    connect(clearBtn, &QPushButton::clicked, output_, &QPlainTextEdit::clear);
    connect(ctrlCBtn, &QPushButton::clicked, this, [this]() {
        if (masterFd_ >= 0) {
            const char sig = 0x03;
            ::write(masterFd_, &sig, 1);
        }
    });
    connect(xtermBtn, &QPushButton::clicked, this, [startDir]() {
        QProcess::startDetached("xterm", {"-bg", "#08090a", "-fg", "#e4e7eb", "-fa", "JetBrains Mono", "-fs", "11"},
                               startDir.isEmpty() ? QDir::homePath() : startDir);
    });

    startShell(startDir.isEmpty() ? QDir::homePath() : startDir);
    input_->setFocus();
}

TerminalWindow::~TerminalWindow() {
    if (notifier_) notifier_->setEnabled(false);
    if (masterFd_ >= 0) ::close(masterFd_);
    if (childPid_ > 0) {
        ::kill(childPid_, SIGTERM);
        ::waitpid(childPid_, nullptr, WNOHANG);
    }
}

void TerminalWindow::startShell(const QString& startDir) {
    int master = -1;
    pid_t pid = ::forkpty(&master, nullptr, nullptr, nullptr);
    if (pid == 0) {
        ::chdir(startDir.toUtf8().constData());
        ::setenv("TERM", "dumb", 1);
        ::setenv("PS1", "\\u@\\h:\\w\\$ ", 1);
        ::execl("/bin/bash", "bash", "-i", nullptr);
        ::_exit(127);
    }
    if (pid > 0 && master >= 0) {
        childPid_ = static_cast<int>(pid);
        masterFd_ = master;
        const int flags = ::fcntl(masterFd_, F_GETFL, 0);
        ::fcntl(masterFd_, F_SETFL, flags | O_NONBLOCK);
        notifier_ = new QSocketNotifier(masterFd_, QSocketNotifier::Read, this);
        connect(notifier_, &QSocketNotifier::activated, this, &TerminalWindow::onPtyReadable);
    } else {
        output_->appendPlainText("Failed to spawn /bin/bash PTY.");
    }
}

void TerminalWindow::onPtyReadable() {
    if (masterFd_ < 0) return;
    char buf[4096];
    QByteArray all;
    while (true) {
        ssize_t n = ::read(masterFd_, buf, sizeof(buf));
        if (n > 0) {
            all.append(buf, static_cast<int>(n));
        } else {
            break;
        }
    }
    if (!all.isEmpty()) {
        appendCleanOutput(all);
    }
}

void TerminalWindow::appendCleanOutput(const QByteArray& raw) {
    const QString cleaned = stripAnsiCodes(QString::fromUtf8(raw));
    QTextCursor cur = output_->textCursor();
    cur.movePosition(QTextCursor::End);
    cur.insertText(cleaned);
    output_->setTextCursor(cur);
    output_->ensureCursorVisible();
}

void TerminalWindow::sendInputLine() {
    if (masterFd_ < 0) return;
    QByteArray line = input_->text().toUtf8();
    line.append('\n');
    ::write(masterFd_, line.constData(), static_cast<size_t>(line.size()));
    input_->clear();
}

// ============================================================================
// EditorWindow (Real Disk File Editor)
// ============================================================================
EditorWindow::EditorWindow(const QString& filePath, QWidget* parent)
    : QMainWindow(parent) {
    setWindowTitle("Editor — Chapri OS");
    resize(760, 520);

    auto* central = new QWidget(this);
    auto* layout = new QVBoxLayout(central);
    layout->setContentsMargins(10, 10, 10, 10);
    layout->setSpacing(6);

    auto* topRow = new QHBoxLayout();
    statusLabel_ = new QLabel("Untitled", this);
    statusLabel_->setFont(QFont("JetBrains Mono", 10));
    auto* openBtn = new QPushButton("Open...", this);
    auto* saveBtn = new QPushButton("Save", this);
    saveBtn->setObjectName("PrimaryBtn");
    topRow->addWidget(statusLabel_, 1);
    topRow->addWidget(openBtn);
    topRow->addWidget(saveBtn);
    layout->addLayout(topRow);

    editor_ = new QPlainTextEdit(this);
    editor_->setFont(QFont("JetBrains Mono", 10));
    layout->addWidget(editor_, 1);
    setCentralWidget(central);

    connect(openBtn, &QPushButton::clicked, this, [this]() {
        const QString p = QFileDialog::getOpenFileName(this, "Open File", QDir::homePath());
        if (!p.isEmpty()) loadFile(p);
    });
    connect(saveBtn, &QPushButton::clicked, this, &EditorWindow::saveFile);

    if (!filePath.isEmpty()) {
        loadFile(filePath);
    }
}

void EditorWindow::loadFile(const QString& path) {
    QFile f(path);
    if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        currentPath_ = path;
        editor_->setPlainText(QString::fromUtf8(f.readAll()));
        statusLabel_->setText(path);
        setWindowTitle("Editor — " + QFileInfo(path).fileName());
    }
}

void EditorWindow::saveFile() {
    if (currentPath_.isEmpty()) {
        currentPath_ = QFileDialog::getSaveFileName(this, "Save File", QDir::homePath() + "/untitled.txt");
        if (currentPath_.isEmpty()) return;
    }
    QFile f(currentPath_);
    if (f.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        f.write(editor_->toPlainText().toUtf8());
        statusLabel_->setText(currentPath_ + " (Saved)");
    }
}

// ============================================================================
// MonitorWindow (Live /proc CPU, Memory & Process Manager)
// ============================================================================
MonitorWindow::MonitorWindow(SysInfoReader* reader, QWidget* parent)
    : QMainWindow(parent), reader_(reader) {
    setWindowTitle("System Monitor — Chapri OS");
    resize(740, 500);

    auto* central = new QWidget(this);
    auto* layout = new QVBoxLayout(central);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setSpacing(10);

    auto* cardsRow = new QHBoxLayout();
    auto* cpuCard = new QFrame(this);
    cpuCard->setObjectName("Card");
    auto* cpuLay = new QVBoxLayout(cpuCard);
    cpuValue_ = new QLabel("CPU: 0%", this);
    cpuValue_->setFont(QFont("JetBrains Mono", 13, QFont::Bold));
    cpuBar_ = new QProgressBar(this);
    cpuBar_->setRange(0, 100);
    cpuLay->addWidget(cpuValue_);
    cpuLay->addWidget(cpuBar_);

    auto* memCard = new QFrame(this);
    memCard->setObjectName("Card");
    auto* memLay = new QVBoxLayout(memCard);
    memValue_ = new QLabel("MEM: 0.0 / 0.0 GB", this);
    memValue_->setFont(QFont("JetBrains Mono", 13, QFont::Bold));
    memBar_ = new QProgressBar(this);
    memBar_->setRange(0, 100);
    memLay->addWidget(memValue_);
    memLay->addWidget(memBar_);

    cardsRow->addWidget(cpuCard);
    cardsRow->addWidget(memCard);
    layout->addLayout(cardsRow);

    auto* metaRow = new QHBoxLayout();
    metaValue_ = new QLabel("Kernel: ...", this);
    metaValue_->setFont(QFont("JetBrains Mono", 10));
    auto* killBtn = new QPushButton("Terminate Selected PID", this);
    metaRow->addWidget(metaValue_, 1);
    metaRow->addWidget(killBtn);
    layout->addLayout(metaRow);

    table_ = new QTableWidget(0, 5, this);
    table_->setHorizontalHeaderLabels({"PID", "Process", "User", "CPU %", "RSS Memory"});
    table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    layout->addWidget(table_, 1);

    setCentralWidget(central);

    connect(killBtn, &QPushButton::clicked, this, [this]() {
        const int row = table_->currentRow();
        if (row < 0) return;
        const int pid = table_->item(row, 0)->text().toInt();
        if (reader_->terminateProcess(pid)) {
            refresh();
        }
    });

    timer_ = new QTimer(this);
    connect(timer_, &QTimer::timeout, this, &MonitorWindow::refresh);
    timer_->start(1600);
    refresh();
}

void MonitorWindow::refresh() {
    const auto t = reader_->readTelemetry();
    cpuValue_->setText(QString("CPU: %1% (%2 Cores)").arg(t.cpuPercent).arg(t.cpuCores));
    cpuBar_->setValue(t.cpuPercent);

    const int memPct = t.totalMemGb > 0 ? static_cast<int>((t.usedMemGb / t.totalMemGb) * 100.0) : 0;
    memValue_->setText(QString("MEM: %1 / %2 GB").arg(t.usedMemGb, 0, 'f', 1).arg(t.totalMemGb, 0, 'f', 1));
    memBar_->setValue(qBound(0, memPct, 100));

    metaValue_->setText(QString("Kernel: %1 (%2)  |  Host: %3  |  Uptime: %4")
                            .arg(t.kernel, t.arch, t.hostname, t.uptime));

    const auto procs = reader_->readProcesses(30);
    table_->setRowCount(procs.size());
    for (int i = 0; i < procs.size(); ++i) {
        table_->setItem(i, 0, new QTableWidgetItem(QString::number(procs[i].pid)));
        table_->setItem(i, 1, new QTableWidgetItem(procs[i].name));
        table_->setItem(i, 2, new QTableWidgetItem(procs[i].user));
        table_->setItem(i, 3, new QTableWidgetItem(QString::number(procs[i].cpuPercent, 'f', 1) + "%"));
        table_->setItem(i, 4, new QTableWidgetItem(procs[i].memText));
    }
}

// ============================================================================
// SoftwareWindow (Real Debian dpkg + apt-cache + apt-get)
// ============================================================================
SoftwareWindow::SoftwareWindow(QWidget* parent)
    : QMainWindow(parent) {
    setWindowTitle("Software Center (APT / dpkg) — Chapri OS");
    resize(760, 500);

    auto* central = new QWidget(this);
    auto* layout = new QVBoxLayout(central);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setSpacing(8);

    auto* topRow = new QHBoxLayout();
    searchEdit_ = new QLineEdit(this);
    searchEdit_->setPlaceholderText("Search Debian APT packages (e.g. vlc, gimp, python3, neovim)...");
    auto* searchBtn = new QPushButton("apt-cache search", this);
    auto* installedBtn = new QPushButton("Installed (dpkg)", this);
    auto* installBtn = new QPushButton("Install Selected", this);
    installBtn->setObjectName("PrimaryBtn");

    topRow->addWidget(searchEdit_, 1);
    topRow->addWidget(searchBtn);
    topRow->addWidget(installedBtn);
    topRow->addWidget(installBtn);
    layout->addLayout(topRow);

    table_ = new QTableWidget(0, 3, this);
    table_->setHorizontalHeaderLabels({"Package", "Version / Summary", "Arch / Source"});
    table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    layout->addWidget(table_, 1);

    statusLabel_ = new QLabel("Reading live Debian dpkg index...", this);
    statusLabel_->setFont(QFont("JetBrains Mono", 10));
    layout->addWidget(statusLabel_);

    setCentralWidget(central);

    connect(searchBtn, &QPushButton::clicked, this, &SoftwareWindow::runAptSearch);
    connect(searchEdit_, &QLineEdit::returnPressed, this, &SoftwareWindow::runAptSearch);
    connect(installedBtn, &QPushButton::clicked, this, &SoftwareWindow::loadInstalledPackages);
    connect(installBtn, &QPushButton::clicked, this, [this]() {
        const int row = table_->currentRow();
        if (row < 0) return;
        installPackage(table_->item(row, 0)->text());
    });

    loadInstalledPackages();
}

void SoftwareWindow::loadInstalledPackages() {
    QProcess p;
    p.start("dpkg-query", {"-W", "-f=${Package}\t${Version}\t${Architecture}\n"});
    p.waitForFinished(2000);
    const QStringList lines = QString::fromUtf8(p.readAllStandardOutput()).split('\n', Qt::SkipEmptyParts);
    const int count = qMin(lines.size(), 150);
    table_->setRowCount(count);
    for (int i = 0; i < count; ++i) {
        const QStringList cols = lines[i].split('\t');
        table_->setItem(i, 0, new QTableWidgetItem(cols.value(0)));
        table_->setItem(i, 1, new QTableWidgetItem(cols.value(1)));
        table_->setItem(i, 2, new QTableWidgetItem(cols.value(2)));
    }
    statusLabel_->setText(QString("Showing %1 of %2 installed Debian packages").arg(count).arg(lines.size()));
}

void SoftwareWindow::runAptSearch() {
    const QString query = searchEdit_->text().trimmed();
    if (query.isEmpty()) {
        loadInstalledPackages();
        return;
    }
    QProcess p;
    p.start("apt-cache", {"search", query});
    p.waitForFinished(3000);
    const QStringList lines = QString::fromUtf8(p.readAllStandardOutput()).split('\n', Qt::SkipEmptyParts);
    const int count = qMin(lines.size(), 100);
    table_->setRowCount(count);
    for (int i = 0; i < count; ++i) {
        const QStringList pair = lines[i].split(" - ");
        table_->setItem(i, 0, new QTableWidgetItem(pair.value(0).trimmed()));
        table_->setItem(i, 1, new QTableWidgetItem(pair.mid(1).join(" - ").trimmed()));
        table_->setItem(i, 2, new QTableWidgetItem("Debian APT"));
    }
    statusLabel_->setText(QString("apt-cache results for '%1': %2").arg(query).arg(lines.size()));
}

void SoftwareWindow::installPackage(const QString& pkgName) {
    statusLabel_->setText("Installing " + pkgName + " via sudo apt-get...");
    QProcess::startDetached("xterm", {
        "-e",
        QString("sudo apt-get update && sudo apt-get install -y %1; echo 'Press Enter to close'; read").arg(pkgName)
    });
}

// ============================================================================
// DriversWindow (Live Mouse/Keyboard X11 Test + Real lsmod / xinput / lspci)
// ============================================================================
DriversWindow::DriversWindow(SysInfoReader* reader, QWidget* parent)
    : QMainWindow(parent), reader_(reader) {
    setWindowTitle("Hardware & Debian Drivers — Chapri OS");
    resize(780, 520);

    auto* central = new QWidget(this);
    auto* layout = new QVBoxLayout(central);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setSpacing(10);

    inputPad_ = new QFrame(this);
    inputPad_->setObjectName("Card");
    inputPad_->setMouseTracking(true);
    inputPad_->setFocusPolicy(Qt::StrongFocus);
    inputPad_->installEventFilter(this);

    auto* padLay = new QVBoxLayout(inputPad_);
    auto* padTitle = new QLabel("LIVE X11 MOUSE & KEYBOARD DRIVER VERIFIER (libinput / evdev / psmouse / atkbd)", this);
    padTitle->setFont(QFont("JetBrains Mono", 10, QFont::Bold));
    auto* padRow = new QHBoxLayout();
    mouseReadout_ = new QLabel("Mouse: move or click inside this card", this);
    mouseReadout_->setFont(QFont("JetBrains Mono", 11));
    keyReadout_ = new QLabel("Keyboard: click card and press any key", this);
    keyReadout_->setFont(QFont("JetBrains Mono", 11));
    padRow->addWidget(mouseReadout_, 1);
    padRow->addWidget(keyReadout_, 1);
    padLay->addWidget(padTitle);
    padLay->addLayout(padRow);
    layout->addWidget(inputPad_);

    auto* tabs = new QTabWidget(this);
    lsmodView_ = new QPlainTextEdit(this);
    lsmodView_->setReadOnly(true);
    lsmodView_->setFont(QFont("JetBrains Mono", 10));

    xinputView_ = new QPlainTextEdit(this);
    xinputView_->setReadOnly(true);
    xinputView_->setFont(QFont("JetBrains Mono", 10));

    pciView_ = new QPlainTextEdit(this);
    pciView_->setReadOnly(true);
    pciView_->setFont(QFont("JetBrains Mono", 10));

    tabs->addTab(xinputView_, "Input Devices (xinput)");
    tabs->addTab(lsmodView_, "Kernel Drivers (/proc/modules)");
    tabs->addTab(pciView_, "PCI / GPU / Storage (lspci + lsblk)");
    layout->addWidget(tabs, 1);

    setCentralWidget(central);
    reloadHardwareTabs();
}

bool DriversWindow::eventFilter(QObject* watched, QEvent* event) {
    if (watched == inputPad_) {
        if (event->type() == QEvent::MouseMove) {
            auto* me = static_cast<QMouseEvent*>(event);
            mouseReadout_->setText(QString("Mouse X:%1 Y:%2").arg(qRound(me->position().x())).arg(qRound(me->position().y())));
        } else if (event->type() == QEvent::MouseButtonPress) {
            auto* me = static_cast<QMouseEvent*>(event);
            const QString btn = me->button() == Qt::LeftButton ? "Left"
                              : me->button() == Qt::RightButton ? "Right" : "Middle";
            mouseReadout_->setText(QString("Mouse Click: %1 (%2,%3)")
                                       .arg(btn)
                                       .arg(qRound(me->position().x()))
                                       .arg(qRound(me->position().y())));
        } else if (event->type() == QEvent::KeyPress) {
            auto* ke = static_cast<QKeyEvent*>(event);
            keyReadout_->setText(QString("Key: '%1' (code 0x%2)")
                                     .arg(ke->text().isEmpty() ? "Special" : ke->text())
                                     .arg(ke->nativeScanCode(), 0, 16));
            return true;
        }
    }
    return QMainWindow::eventFilter(watched, event);
}

void DriversWindow::reloadHardwareTabs() {
    lsmodView_->setPlainText(reader_->readKernelModules());

    auto runCmd = [](const QString& cmd, const QStringList& args) {
        QProcess p;
        p.start(cmd, args);
        p.waitForFinished(1500);
        return QString::fromUtf8(p.readAllStandardOutput() + p.readAllStandardError());
    };
    xinputView_->setPlainText(runCmd("xinput", {"list"}));
    pciView_->setPlainText("=== PCI BUS (lspci) ===\n" + runCmd("lspci", {}) +
                           "\n=== BLOCK DEVICES (lsblk) ===\n" + runCmd("lsblk", {}));
}

// ============================================================================
// SettingsWindow (Real Display, Audio, Keyboard, Wallpaper, Accent, About)
// ============================================================================
SettingsWindow::SettingsWindow(
    SysInfoReader* reader,
    WallpaperMode currentWallpaper,
    AccentTone currentAccent,
    std::function<void(WallpaperMode)> onWallpaperChanged,
    std::function<void(AccentTone)> onAccentChanged,
    QWidget* parent
)
    : QMainWindow(parent) {
    setWindowTitle("Settings — Chapri OS");
    resize(700, 480);

    auto* central = new QWidget(this);
    auto* layout = new QVBoxLayout(central);
    layout->setContentsMargins(14, 14, 14, 14);
    layout->setSpacing(12);

    // Wallpaper card
    auto* wallCard = new QFrame(this);
    wallCard->setObjectName("Card");
    auto* wallLay = new QHBoxLayout(wallCard);
    wallLay->addWidget(new QLabel("Desktop Wallpaper:", this), 1);
    auto* obsBtn = new QPushButton("Obsidian Matte", this);
    auto* gridBtn = new QPushButton("Carbon Grid", this);
    auto* slateBtn = new QPushButton("Slate Gradient", this);
    wallLay->addWidget(obsBtn);
    wallLay->addWidget(gridBtn);
    wallLay->addWidget(slateBtn);
    layout->addWidget(wallCard);

    connect(obsBtn, &QPushButton::clicked, this, [onWallpaperChanged]() { onWallpaperChanged(WallpaperMode::ObsidianMatte); });
    connect(gridBtn, &QPushButton::clicked, this, [onWallpaperChanged]() { onWallpaperChanged(WallpaperMode::CarbonGrid); });
    connect(slateBtn, &QPushButton::clicked, this, [onWallpaperChanged]() { onWallpaperChanged(WallpaperMode::SlateGradient); });

    // Accent tone card
    auto* accCard = new QFrame(this);
    accCard->setObjectName("Card");
    auto* accLay = new QHBoxLayout(accCard);
    accLay->addWidget(new QLabel("Monochrome Accent:", this), 1);
    auto* platBtn = new QPushButton("Platinum", this);
    auto* sltBtn = new QPushButton("Slate", this);
    auto* gunBtn = new QPushButton("Gunmetal", this);
    auto* titBtn = new QPushButton("Titanium", this);
    accLay->addWidget(platBtn);
    accLay->addWidget(sltBtn);
    accLay->addWidget(gunBtn);
    accLay->addWidget(titBtn);
    layout->addWidget(accCard);

    connect(platBtn, &QPushButton::clicked, this, [onAccentChanged]() { onAccentChanged(AccentTone::Platinum); });
    connect(sltBtn, &QPushButton::clicked, this, [onAccentChanged]() { onAccentChanged(AccentTone::Slate); });
    connect(gunBtn, &QPushButton::clicked, this, [onAccentChanged]() { onAccentChanged(AccentTone::Gunmetal); });
    connect(titBtn, &QPushButton::clicked, this, [onAccentChanged]() { onAccentChanged(AccentTone::Titanium); });

    // Display & Keyboard hardware card
    auto* hwCard = new QFrame(this);
    hwCard->setObjectName("Card");
    auto* hwLay = new QHBoxLayout(hwCard);
    hwLay->addWidget(new QLabel("Keyboard Layout (setxkbmap):", this));
    auto* kbdBox = new QComboBox(this);
    kbdBox->addItems({"us", "in", "gb", "de", "es", "fr"});
    auto* applyKbd = new QPushButton("Apply", this);
    auto* autoDisp = new QPushButton("Auto Display (xrandr)", this);
    hwLay->addWidget(kbdBox);
    hwLay->addWidget(applyKbd);
    hwLay->addWidget(autoDisp);
    layout->addWidget(hwCard);

    connect(applyKbd, &QPushButton::clicked, this, [kbdBox]() {
        QProcess::startDetached("setxkbmap", {kbdBox->currentText()});
    });
    connect(autoDisp, &QPushButton::clicked, this, []() {
        QProcess::startDetached("xrandr", {"--auto"});
    });

    // OS Info (/etc/os-release + uname)
    auto* infoBox = new QPlainTextEdit(this);
    infoBox->setReadOnly(true);
    infoBox->setFont(QFont("JetBrains Mono", 10));
    const auto t = reader->readTelemetry();
    infoBox->setPlainText(
        "CHAPRI OS 1.0 (NATIVE C++ / QT6 DESKTOP SHELL)\n"
        "Kernel: " + t.kernel + " (" + t.arch + ")\n"
        "Hostname: " + t.hostname + "\n\n" + t.osRelease
    );
    layout->addWidget(infoBox, 1);

    Q_UNUSED(currentWallpaper);
    Q_UNUSED(currentAccent);
    setCentralWidget(central);
}

} // namespace chapri
