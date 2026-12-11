#pragma once

#include <QColor>
#include <QIcon>
#include <QPixmap>
#include <QString>

namespace chapri {

class Icons {
public:
    static QPixmap appPixmap(const QString& id, int size, double dpr = 1.0);
    static QIcon appIcon(const QString& id, int size = 32);

    static QPixmap filePixmap(const QString& kind, int size, const QString& badgeText = QString(), double dpr = 1.0);
    static QPixmap chapriLogoPixmap(int size, const QColor& tint = QColor(), double dpr = 1.0);

    static QString fileKindForPath(const QString& path);
    static QString badgeForPath(const QString& path);
};

} // namespace chapri
