#pragma once

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QList>
#include <QPoint>
#include <QStandardPaths>
#include <QString>
#include <QStringList>
#include <QtGlobal>

#include <cmath>
#include <functional>

namespace chapri {

enum class AppId {
    Finder,
    Launchpad,
    LiquidGlass,
    Safari,
    Notes,
    Photos,
    Music,
    Messages,
    Mail,
    Terminal,
    Calculator,
    Preview,
    Settings,
    Installer,
    Trash
};

enum class WallpaperId {
    Crimson,
    Tahoe,
    Bamboo,
    Sequoia,
    Sonoma,
    Obsidian,
    Custom
};

enum class GlassType {
    Regular,
    Clear,
    Frosted,
    Smoked
};

enum class WindowButtonSide {
    Left,
    Right
};

enum class WindowButtonStyle {
    Traffic,
    Glass,
    Minimal
};

struct GlassParams {
    QString preset = "regular";
    double refraction = 1.38;
    double bezelWidth = 20.0;
    double dispersion = 0.88;
    double blurRadius = 1.6;
    double specular = 1.0;
    double fresnel = 0.9;
    double tintAlpha = 0.08;

    static GlassParams regular() {
        return {"regular", 1.38, 20.0, 0.88, 1.6, 1.0, 0.9, 0.08};
    }
    static GlassParams clear() {
        return {"clear", 1.55, 24.0, 1.15, 0.4, 1.05, 0.95, 0.03};
    }
    static GlassParams frosted() {
        return {"frosted", 0.85, 18.0, 0.48, 10.5, 0.78, 0.68, 0.16};
    }
};

struct DesktopCustomization {
    bool darkMode = true;
    WallpaperId wallpaper = WallpaperId::Crimson;
    QString customWallpaperPath;
    GlassParams glass = GlassParams::regular();

    GlassType dockGlassType = GlassType::Regular;
    int dockOpacity = 52;
    int dockCornerRadius = 22;
    int dockIconSize = 52;
    bool dockMagnification = true;

    int topBarHeight = 28;
    GlassType topBarGlassType = GlassType::Regular;
    int topBarOpacity = 44;

    int windowRadius = 16;
    double windowBlur = 2.8;
    double gaussianBlur = 3.2;
    double frostBlur = 8.5;
    int windowOpacity = 54;
    WindowButtonSide windowButtonSide = WindowButtonSide::Left;
    WindowButtonStyle windowButtonStyle = WindowButtonStyle::Traffic;

    int uiScale = 100;
    bool showGlassPill = false;

    // Desktop icon grid snapping
    bool desktopGridSnap = true;
    int desktopGridCell = 104;

    // Movable / removable / customizable desktop clock
    bool showClock = true;
    QString clockPlacement = "top-center"; // top-center, top-left, top-right, center, custom
    QPoint clockPos = QPoint(-1, -1);
    bool clockFormat24h = true;
    QString clockStyle = "glass"; // glass, stencil

    // Lock screen customization & password (SHA-256 hex; empty = no password)
    QString lockPasswordHash;
    QString lockDisplayName;
    WallpaperId lockWallpaper = WallpaperId::Tahoe;
    QString lockCustomWallpaperPath;
    QString lockClockStyle = "stencil"; // stencil, glass

    QStringList pinnedApps = {
        "finder", "launchpad", "liquidglass", "safari",
        "notes", "photos", "terminal", "calculator", "settings", "installer"
    };

    static QString glassTypeName(GlassType t) {
        switch (t) {
            case GlassType::Clear: return "clear";
            case GlassType::Frosted: return "frosted";
            case GlassType::Smoked: return "smoked";
            default: return "regular";
        }
    }

    static GlassType glassTypeFromName(const QString& n) {
        if (n == "clear") return GlassType::Clear;
        if (n == "frosted") return GlassType::Frosted;
        if (n == "smoked") return GlassType::Smoked;
        return GlassType::Regular;
    }

    static QString wallpaperName(WallpaperId w) {
        switch (w) {
            case WallpaperId::Tahoe: return "tahoe";
            case WallpaperId::Bamboo: return "bamboo";
            case WallpaperId::Sequoia: return "sequoia";
            case WallpaperId::Sonoma: return "sonoma";
            case WallpaperId::Obsidian: return "obsidian";
            case WallpaperId::Custom: return "custom";
            default: return "crimson";
        }
    }

    static WallpaperId wallpaperFromName(const QString& n) {
        if (n == "tahoe") return WallpaperId::Tahoe;
        if (n == "bamboo") return WallpaperId::Bamboo;
        if (n == "sequoia") return WallpaperId::Sequoia;
        if (n == "sonoma") return WallpaperId::Sonoma;
        if (n == "obsidian") return WallpaperId::Obsidian;
        if (n == "custom") return WallpaperId::Custom;
        return WallpaperId::Crimson;
    }

    GlassParams resolvedPanelGlass(GlassType t, int opacityPct, double blurOverride = -1.0) const {
        double y = qBound(0.10, opacityPct / 100.0, 0.95);
        GlassParams out = glass;
        switch (t) {
            case GlassType::Clear:
                out.refraction = 0.95;
                out.blurRadius = (blurOverride >= 0.0) ? blurOverride : qMax(0.2, gaussianBlur * 0.3);
                out.tintAlpha = y * 0.45;
                out.bezelWidth = 10.0;
                break;
            case GlassType::Frosted:
                out.refraction = 0.65;
                out.blurRadius = (blurOverride >= 0.0) ? blurOverride : frostBlur;
                out.tintAlpha = y * (darkMode ? 0.86 : 0.74);
                out.bezelWidth = 14.0;
                break;
            case GlassType::Smoked:
                out.refraction = 0.55;
                out.blurRadius = (blurOverride >= 0.0) ? blurOverride : qMax(2.0, gaussianBlur * 1.15);
                out.tintAlpha = qMin(0.92, y * 1.15);
                out.bezelWidth = 12.0;
                break;
            case GlassType::Regular:
            default:
                out.refraction = 0.80;
                out.blurRadius = (blurOverride >= 0.0) ? blurOverride : gaussianBlur;
                out.tintAlpha = y * (darkMode ? 0.70 : 0.55);
                out.bezelWidth = 12.0;
                break;
        }
        return out;
    }

    static QString configDir() {
        QString dir = QDir::homePath() + "/.config/chapri-os";
        QDir().mkpath(dir);
        return dir;
    }

    void save() const {
        QJsonObject obj;
        obj["darkMode"] = darkMode;
        obj["wallpaper"] = wallpaperName(wallpaper);
        obj["customWallpaperPath"] = customWallpaperPath;
        obj["glassPreset"] = glass.preset;
        obj["refraction"] = glass.refraction;
        obj["bezelWidth"] = glass.bezelWidth;
        obj["dispersion"] = glass.dispersion;
        obj["blurRadius"] = glass.blurRadius;
        obj["specular"] = glass.specular;
        obj["fresnel"] = glass.fresnel;
        obj["tintAlpha"] = glass.tintAlpha;
        obj["dockGlassType"] = glassTypeName(dockGlassType);
        obj["dockOpacity"] = dockOpacity;
        obj["dockCornerRadius"] = dockCornerRadius;
        obj["dockIconSize"] = dockIconSize;
        obj["dockMagnification"] = dockMagnification;
        obj["topBarHeight"] = topBarHeight;
        obj["topBarGlassType"] = glassTypeName(topBarGlassType);
        obj["topBarOpacity"] = topBarOpacity;
        obj["windowRadius"] = windowRadius;
        obj["windowBlur"] = windowBlur;
        obj["gaussianBlur"] = gaussianBlur;
        obj["frostBlur"] = frostBlur;
        obj["windowOpacity"] = windowOpacity;
        obj["windowButtonSide"] = (windowButtonSide == WindowButtonSide::Right) ? "right" : "left";
        obj["windowButtonStyle"] = (windowButtonStyle == WindowButtonStyle::Glass) ? "glass"
            : (windowButtonStyle == WindowButtonStyle::Minimal ? "minimal" : "traffic");
        obj["uiScale"] = uiScale;
        obj["showGlassPill"] = showGlassPill;

        obj["desktopGridSnap"] = desktopGridSnap;
        obj["desktopGridCell"] = desktopGridCell;

        obj["showClock"] = showClock;
        obj["clockPlacement"] = clockPlacement;
        obj["clockPosX"] = clockPos.x();
        obj["clockPosY"] = clockPos.y();
        obj["clockFormat24h"] = clockFormat24h;
        obj["clockStyle"] = clockStyle;

        obj["lockPasswordHash"] = lockPasswordHash;
        obj["lockDisplayName"] = lockDisplayName;
        obj["lockWallpaper"] = wallpaperName(lockWallpaper);
        obj["lockCustomWallpaperPath"] = lockCustomWallpaperPath;
        obj["lockClockStyle"] = lockClockStyle;

        QJsonArray arr;
        for (const QString& p : pinnedApps) arr.append(p);
        obj["pinnedApps"] = arr;

        QFile f(configDir() + "/appearance.json");
        if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            f.write(QJsonDocument(obj).toJson(QJsonDocument::Indented));
        }
    }

    static DesktopCustomization load() {
        DesktopCustomization c;
        QFile f(configDir() + "/appearance.json");
        if (!f.open(QIODevice::ReadOnly)) return c;
        QJsonObject obj = QJsonDocument::fromJson(f.readAll()).object();
        if (obj.isEmpty()) return c;
        if (obj.contains("darkMode")) c.darkMode = obj["darkMode"].toBool(true);
        if (obj.contains("wallpaper")) c.wallpaper = wallpaperFromName(obj["wallpaper"].toString("crimson"));
        c.customWallpaperPath = obj["customWallpaperPath"].toString();
        c.glass.preset = obj["glassPreset"].toString("regular");
        if (obj.contains("refraction")) c.glass.refraction = obj["refraction"].toDouble(1.38);
        if (obj.contains("bezelWidth")) c.glass.bezelWidth = obj["bezelWidth"].toDouble(20.0);
        if (obj.contains("dispersion")) c.glass.dispersion = obj["dispersion"].toDouble(0.88);
        if (obj.contains("blurRadius")) c.glass.blurRadius = obj["blurRadius"].toDouble(1.6);
        if (obj.contains("specular")) c.glass.specular = obj["specular"].toDouble(1.0);
        if (obj.contains("fresnel")) c.glass.fresnel = obj["fresnel"].toDouble(0.9);
        if (obj.contains("tintAlpha")) c.glass.tintAlpha = obj["tintAlpha"].toDouble(0.08);
        c.dockGlassType = glassTypeFromName(obj["dockGlassType"].toString("regular"));
        c.dockOpacity = qBound(15, obj["dockOpacity"].toInt(52), 95);
        c.dockCornerRadius = qBound(10, obj["dockCornerRadius"].toInt(22), 32);
        c.dockIconSize = qBound(36, obj["dockIconSize"].toInt(52), 68);
        if (obj.contains("dockMagnification")) c.dockMagnification = obj["dockMagnification"].toBool(true);
        c.topBarHeight = qBound(24, obj["topBarHeight"].toInt(28), 38);
        c.topBarGlassType = glassTypeFromName(obj["topBarGlassType"].toString("regular"));
        c.topBarOpacity = qBound(15, obj["topBarOpacity"].toInt(44), 95);
        c.windowRadius = qBound(0, obj["windowRadius"].toInt(16), 26);
        if (obj.contains("windowBlur")) c.windowBlur = qBound(0.0, obj["windowBlur"].toDouble(2.8), 16.0);
        if (obj.contains("gaussianBlur")) c.gaussianBlur = qBound(0.0, obj["gaussianBlur"].toDouble(3.2), 20.0);
        if (obj.contains("frostBlur")) c.frostBlur = qBound(0.0, obj["frostBlur"].toDouble(8.5), 24.0);
        c.windowOpacity = qBound(20, obj["windowOpacity"].toInt(54), 95);
        c.windowButtonSide = (obj["windowButtonSide"].toString() == "right") ? WindowButtonSide::Right : WindowButtonSide::Left;
        QString bstyle = obj["windowButtonStyle"].toString("traffic");
        c.windowButtonStyle = (bstyle == "glass") ? WindowButtonStyle::Glass
            : (bstyle == "minimal" ? WindowButtonStyle::Minimal : WindowButtonStyle::Traffic);
        c.uiScale = qBound(85, obj["uiScale"].toInt(100), 125);
        c.showGlassPill = obj["showGlassPill"].toBool(false);

        if (obj.contains("desktopGridSnap")) c.desktopGridSnap = obj["desktopGridSnap"].toBool(true);
        if (obj.contains("desktopGridCell")) c.desktopGridCell = qBound(84, obj["desktopGridCell"].toInt(104), 140);

        if (obj.contains("showClock")) c.showClock = obj["showClock"].toBool(true);
        if (obj.contains("clockPlacement")) c.clockPlacement = obj["clockPlacement"].toString("top-center");
        if (obj.contains("clockPosX") && obj.contains("clockPosY")) {
            c.clockPos = QPoint(obj["clockPosX"].toInt(-1), obj["clockPosY"].toInt(-1));
        }
        if (obj.contains("clockFormat24h")) c.clockFormat24h = obj["clockFormat24h"].toBool(true);
        if (obj.contains("clockStyle")) c.clockStyle = obj["clockStyle"].toString("glass");

        c.lockPasswordHash = obj["lockPasswordHash"].toString();
        c.lockDisplayName = obj["lockDisplayName"].toString();
        if (obj.contains("lockWallpaper")) c.lockWallpaper = wallpaperFromName(obj["lockWallpaper"].toString("tahoe"));
        c.lockCustomWallpaperPath = obj["lockCustomWallpaperPath"].toString();
        if (obj.contains("lockClockStyle")) c.lockClockStyle = obj["lockClockStyle"].toString("stencil");

        QJsonArray arr = obj["pinnedApps"].toArray();
        if (!arr.isEmpty()) {
            c.pinnedApps.clear();
            for (const QJsonValue& v : arr) {
                if (!v.toString().isEmpty()) c.pinnedApps.append(v.toString());
            }
        }
        return c;
    }
};

struct AppMetaInfo {
    AppId id;
    QString key;
    QString label;
    QString category;
    int defaultW;
    int defaultH;
    int minW;
    int minH;
};

inline QList<AppMetaInfo> allAppsMeta() {
    return {
        {AppId::Finder,      "finder",      "Chapri Files",        "Files",     840, 520, 560, 360},
        {AppId::Launchpad,   "launchpad",   "Applications",        "Launcher",  600, 400, 400, 300},
        {AppId::LiquidGlass, "liquidglass", "Liquid Glass Studio", "Shaders",   780, 490, 540, 360},
        {AppId::Safari,      "safari",      "Firefox",             "Browser",   860, 540, 520, 360},
        {AppId::Notes,       "notes",       "Mousepad",            "Editor",    740, 480, 480, 340},
        {AppId::Photos,      "photos",      "gThumb",              "Media",     780, 500, 520, 340},
        {AppId::Music,       "music",       "Strawberry",          "Music",     460, 420, 360, 340},
        {AppId::Messages,    "messages",    "Element",             "Chat",      480, 460, 360, 340},
        {AppId::Mail,        "mail",        "Thunderbird",         "Mail",      720, 460, 480, 340},
        {AppId::Terminal,    "terminal",    "Terminal",            "System",    660, 420, 420, 260},
        {AppId::Calculator,  "calculator",  "Calculator",          "Utilities", 280, 410, 260, 380},
        {AppId::Preview,     "preview",     "Ristretto",           "Images",    740, 480, 480, 340},
        {AppId::Settings,    "settings",    "Linux Settings",      "System",    800, 540, 560, 400},
        {AppId::Installer,   "installer",   "Install Chapri OS",   "System",    780, 560, 620, 440},
        {AppId::Trash,       "trash",       "Trash",               "Trash",     760, 480, 520, 340},
    };
}

inline AppMetaInfo appMetaForKey(const QString& key) {
    for (const auto& m : allAppsMeta()) {
        if (m.key == key) return m;
    }
    return allAppsMeta().first();
}

inline AppMetaInfo appMetaForId(AppId id) {
    for (const auto& m : allAppsMeta()) {
        if (m.id == id) return m;
    }
    return allAppsMeta().first();
}

struct DesktopMetadataStore {
    static QHash<QString, QPoint> loadPositions() {
        QHash<QString, QPoint> out;
        QFile f(DesktopCustomization::configDir() + "/desktop-icons.conf");
        if (!f.open(QIODevice::ReadOnly)) return out;
        QJsonObject obj = QJsonDocument::fromJson(f.readAll()).object();
        for (auto it = obj.begin(); it != obj.end(); ++it) {
            QJsonObject pt = it.value().toObject();
            out.insert(it.key(), QPoint(pt["x"].toInt(), pt["y"].toInt()));
        }
        return out;
    }

    static void savePositions(const QHash<QString, QPoint>& map) {
        QJsonObject obj;
        for (auto it = map.begin(); it != map.end(); ++it) {
            QJsonObject pt;
            pt["x"] = it.value().x();
            pt["y"] = it.value().y();
            obj[it.key()] = pt;
        }
        QFile f(DesktopCustomization::configDir() + "/desktop-icons.conf");
        if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            f.write(QJsonDocument(obj).toJson(QJsonDocument::Compact));
        }
    }

    static QHash<QString, QStringList> loadTags() {
        QHash<QString, QStringList> out;
        QFile f(DesktopCustomization::configDir() + "/tags.conf");
        if (!f.open(QIODevice::ReadOnly)) return out;
        QJsonObject obj = QJsonDocument::fromJson(f.readAll()).object();
        for (auto it = obj.begin(); it != obj.end(); ++it) {
            QStringList tags;
            for (const auto& v : it.value().toArray()) tags.append(v.toString());
            if (!tags.isEmpty()) out.insert(it.key(), tags);
        }
        return out;
    }

    static void saveTags(const QHash<QString, QStringList>& map) {
        QJsonObject obj;
        for (auto it = map.begin(); it != map.end(); ++it) {
            if (it.value().isEmpty()) continue;
            QJsonArray arr;
            for (const QString& t : it.value()) arr.append(t);
            obj[it.key()] = arr;
        }
        QFile f(DesktopCustomization::configDir() + "/tags.conf");
        if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            f.write(QJsonDocument(obj).toJson(QJsonDocument::Compact));
        }
    }
};

struct TrashHelper {
    static QString filesDir() {
        QString d = QDir::homePath() + "/.local/share/Trash/files";
        QDir().mkpath(d);
        return d;
    }
    static QString infoDir() {
        QString d = QDir::homePath() + "/.local/share/Trash/info";
        QDir().mkpath(d);
        return d;
    }
    static int itemCount() {
        QDir d(filesDir());
        return d.entryList(QDir::NoDotAndDotDot | QDir::AllEntries | QDir::Hidden).size();
    }
    static bool moveToTrash(const QString& path) {
        QFileInfo fi(path);
        if (!fi.exists()) return false;
        QString base = fi.fileName();
        QString dest = filesDir() + "/" + base;
        int n = 1;
        while (QFileInfo::exists(dest)) {
            dest = filesDir() + "/" + fi.completeBaseName() + QString("_%1").arg(n++) +
                   (fi.suffix().isEmpty() ? "" : ("." + fi.suffix()));
        }
        QString destName = QFileInfo(dest).fileName();
        if (!QFile::rename(path, dest)) return false;

        QFile info(infoDir() + "/" + destName + ".trashinfo");
        if (info.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QByteArray txt = "[Trash Info]\nPath=" + path.toUtf8() + "\n";
            info.write(txt);
        }
        return true;
    }
    static bool restoreFromTrash(const QString& trashItemName) {
        QString src = filesDir() + "/" + trashItemName;
        if (!QFileInfo::exists(src)) return false;
        QString origPath = QDir::homePath() + "/Desktop/" + trashItemName;
        QString infoPath = infoDir() + "/" + trashItemName + ".trashinfo";
        QFile info(infoPath);
        if (info.open(QIODevice::ReadOnly | QIODevice::Text)) {
            while (!info.atEnd()) {
                QString line = QString::fromUtf8(info.readLine()).trimmed();
                if (line.startsWith("Path=")) {
                    QString p = line.mid(5);
                    if (!p.isEmpty()) origPath = p;
                }
            }
        }
        QDir().mkpath(QFileInfo(origPath).absolutePath());
        QString target = origPath;
        if (QFileInfo::exists(target)) {
            QFileInfo oi(origPath);
            target = oi.absolutePath() + "/" + oi.completeBaseName() + "_restored" +
                     (oi.suffix().isEmpty() ? "" : ("." + oi.suffix()));
        }
        if (QFile::rename(src, target)) {
            QFile::remove(infoPath);
            return true;
        }
        return false;
    }
    static void emptyTrash() {
        QDir fd(filesDir());
        for (const QFileInfo& fi : fd.entryInfoList(QDir::NoDotAndDotDot | QDir::AllEntries | QDir::Hidden)) {
            if (fi.isDir()) QDir(fi.absoluteFilePath()).removeRecursively();
            else QFile::remove(fi.absoluteFilePath());
        }
        QDir id(infoDir());
        for (const QFileInfo& fi : id.entryInfoList(QDir::Files | QDir::Hidden)) {
            QFile::remove(fi.absoluteFilePath());
        }
    }
};

struct ShellCallbacks {
    std::function<void(const QString& appKey, const QString& arg)> launchApp;
    std::function<void(const QString& path)> openFile;
    std::function<void(const QString& path)> quickLook;
    std::function<void(const QString& path)> getInfo;
    std::function<void()> toggleSpotlight;
    std::function<void()> toggleLaunchpad;
    std::function<void()> toggleControlCenter;
    std::function<void()> showAbout;
    std::function<void()> lockScreen;
    std::function<void()> restartBarAndDesktop;
    std::function<void()> applyCustomization;
};

} // namespace chapri
