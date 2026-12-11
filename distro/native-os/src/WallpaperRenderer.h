#pragma once

#include "DesktopState.h"

#include <QImage>
#include <QSize>
#include <QString>

namespace chapri {

struct WallpaperOption {
    WallpaperId id;
    QString key;
    QString name;
    QString subtitle;
    QString accentHex;
};

class WallpaperRenderer {
public:
    static QList<WallpaperOption> presets();

    const QImage& renderToScene(const QSize& size, WallpaperId id, const QString& customPath = QString());
    QImage renderPreview(const QSize& size, WallpaperId id, const QString& customPath = QString()) const;

private:
    void paintWallpaper(QPainter& p, int w, int h, WallpaperId id, const QString& customPath) const;

    QImage scene_;
    QSize cachedSize_;
    WallpaperId cachedId_ = WallpaperId::Crimson;
    QString cachedCustom_;
};

} // namespace chapri
