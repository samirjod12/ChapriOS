#pragma once

#include "DesktopState.h"

#include <QImage>
#include <QRect>
#include <QString>

namespace chapri {

class GlassRenderer {
public:
    static QImage renderGlassPanel(
        const QImage& scene,
        const QRect& panelRect,
        double radius,
        const GlassParams& params,
        bool darkMode
    );

    static QImage renderMaskedClock(
        const QImage& scene,
        const QRect& clockRect,
        const QString& timeText,
        const GlassParams& params
    );

    static QImage renderStencilClock(
        const QImage& scene,
        const QRect& clockRect,
        const QString& timeText
    );
};

} // namespace chapri
