#include "Icons.h"

#include <QColor>
#include <QCoreApplication>
#include <QFileInfo>
#include <QHash>
#include <QImage>
#include <QPainter>
#include <QPainterPath>
#include <QSvgRenderer>

#include <cmath>

namespace chapri {

namespace {

QHash<QString, QPixmap>& pixmapCache() {
    static QHash<QString, QPixmap> cache;
    return cache;
}

QImage loadChapriLogoImage() {
    static QImage cached;
    static bool tried = false;
    if (!tried) {
        tried = true;
        const QStringList candidates = {
            "/usr/share/pixmaps/chapri-circle-logo.png",
            "/usr/share/icons/hicolor/256x256/apps/chapri-os.png",
            QCoreApplication::applicationDirPath() + "/../../public/assets/chapri-circle-logo.png",
            "public/assets/chapri-circle-logo.png"
        };
        for (const QString& p : candidates) {
            if (QFileInfo::exists(p)) {
                QImage img(p);
                if (!img.isNull()) {
                    cached = img;
                    break;
                }
            }
        }
    }
    return cached;
}

QByteArray chapriCsFallbackSvg(const QString& strokeHex, double strokeOpacity) {
    return QString(R"SVG(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100">
  <defs>
    <linearGradient id="cs-metal" x1="0" y1="0" x2="1" y2="1">
      <stop offset="0%" stop-color="#FFFFFF" stop-opacity="%2"/>
      <stop offset="50%" stop-color="%1" stop-opacity="%2"/>
      <stop offset="100%" stop-color="#94A3B8" stop-opacity="%2"/>
    </linearGradient>
  </defs>
  <circle cx="50" cy="50" r="42" fill="none" stroke="url(#cs-metal)" stroke-width="5.5"/>
  <path d="M62,31 C53,23 36,24 28,36 C21,46 23,63 35,70 C45,76 58,74 65,65" fill="none" stroke="url(#cs-metal)" stroke-width="7.5" stroke-linecap="round"/>
  <path d="M67,38 C60,33 48,35 45,42 C42,49 59,51 57,59 C55,66 43,68 36,63" fill="none" stroke="url(#cs-metal)" stroke-width="6.5" stroke-linecap="round"/>
</svg>)SVG").arg(strokeHex).arg(strokeOpacity, 0, 'f', 2).toUtf8();
}

QPixmap renderSvgString(const QString& cacheKey, const QByteArray& svgData, int size, double dpr) {
    const QString fullKey = QString("%1@%2x%3").arg(cacheKey).arg(size).arg(dpr, 0, 'f', 2);
    auto it = pixmapCache().constFind(fullKey);
    if (it != pixmapCache().cend()) {
        return it.value();
    }

    const int px = qMax(1, static_cast<int>(std::lround(size * dpr)));
    QPixmap pm(px, px);
    pm.fill(Qt::transparent);
    pm.setDevicePixelRatio(dpr);

    QSvgRenderer renderer(svgData);
    if (renderer.isValid()) {
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);
        renderer.render(&p, QRectF(0, 0, size, size));
    }

    pixmapCache().insert(fullKey, pm);
    return pm;
}

QByteArray appSvgMarkup(const QString& id) {
    if (id == "finder") {
        return R"SVG(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100">
  <defs>
    <linearGradient id="ico-ch-bg" x1="0" y1="0" x2="1" y2="1">
      <stop offset="0%" stop-color="#1E293B"/>
      <stop offset="52%" stop-color="#0F172A"/>
      <stop offset="100%" stop-color="#020617"/>
    </linearGradient>
    <radialGradient id="ico-ch-glow" cx="35%" cy="28%" r="68%">
      <stop offset="0%" stop-color="#38BDF8" stop-opacity="0.32"/>
      <stop offset="100%" stop-color="#000000" stop-opacity="0"/>
    </radialGradient>
    <linearGradient id="ico-ch-silver" x1="0" y1="0" x2="1" y2="1">
      <stop offset="0%" stop-color="#F8FAFC"/>
      <stop offset="50%" stop-color="#CBD5E1"/>
      <stop offset="100%" stop-color="#64748B"/>
    </linearGradient>
  </defs>
  <rect x="6" y="6" width="88" height="88" rx="21" fill="url(#ico-ch-bg)"/>
  <rect x="6" y="6" width="88" height="88" rx="21" fill="url(#ico-ch-glow)"/>
  <circle cx="50" cy="50" r="29" fill="none" stroke="url(#ico-ch-silver)" stroke-width="4.2"/>
  <path d="M60,36 C52,29 39,30 33,40 C28,49 30,61 40,67 C48,72 58,70 63,63" fill="none" stroke="url(#ico-ch-silver)" stroke-width="5.6" stroke-linecap="round"/>
  <path d="M63,41 C57,37 48,39 46,44 C44,49 56,51 55,57 C53,62 44,64 39,60" fill="none" stroke="url(#ico-ch-silver)" stroke-width="4.8" stroke-linecap="round"/>
  <rect x="6.75" y="6.75" width="86.5" height="86.5" rx="20.25" fill="none" stroke="#FFFFFF" stroke-opacity="0.32" stroke-width="1.5"/>
</svg>)SVG";
    }
    if (id == "installer") {
        return R"SVG(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100">
  <defs>
    <linearGradient id="ico-inst-bg" x1="0" y1="0" x2="1" y2="1">
      <stop offset="0%" stop-color="#0F172A"/>
      <stop offset="50%" stop-color="#1E3A8A"/>
      <stop offset="100%" stop-color="#0284C7"/>
    </linearGradient>
    <linearGradient id="ico-inst-drv" x1="0" y1="0" x2="0" y2="1">
      <stop offset="0%" stop-color="#F8FAFC"/>
      <stop offset="100%" stop-color="#CBD5E1"/>
    </linearGradient>
  </defs>
  <rect x="6" y="6" width="88" height="88" rx="21" fill="url(#ico-inst-bg)"/>
  <rect x="27" y="47" width="46" height="33" rx="6" fill="url(#ico-inst-drv)"/>
  <rect x="36" y="68" width="28" height="4.5" rx="2.2" fill="#0F172A" fill-opacity="0.55"/>
  <circle cx="63" cy="70.2" r="2.3" fill="#22C55E"/>
  <path d="M50,20 V44 M38,34 L50,46 L62,34" fill="none" stroke="#38BDF8" stroke-width="6.5" stroke-linecap="round" stroke-linejoin="round"/>
  <rect x="6.75" y="6.75" width="86.5" height="86.5" rx="20.25" fill="none" stroke="#FFFFFF" stroke-opacity="0.35" stroke-width="1.5"/>
</svg>)SVG";
    }
    if (id == "launchpad") {
        return R"SVG(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100">
  <defs>
    <linearGradient id="ico-lp-bg" x1="0" y1="0" x2="1" y2="1">
      <stop offset="0%" stop-color="#3F3F46"/>
      <stop offset="100%" stop-color="#18181B"/>
    </linearGradient>
  </defs>
  <rect x="6" y="6" width="88" height="88" rx="21" fill="url(#ico-lp-bg)"/>
  <rect x="20" y="20" width="16" height="16" rx="4.2" fill="#FF5E57"/>
  <rect x="42" y="20" width="16" height="16" rx="4.2" fill="#FFBD2E"/>
  <rect x="64" y="20" width="16" height="16" rx="4.2" fill="#28C840"/>
  <rect x="20" y="42" width="16" height="16" rx="4.2" fill="#38BDF8"/>
  <rect x="42" y="42" width="16" height="16" rx="4.2" fill="#A855F7"/>
  <rect x="64" y="42" width="16" height="16" rx="4.2" fill="#F43F5E"/>
  <rect x="20" y="64" width="16" height="16" rx="4.2" fill="#FB923C"/>
  <rect x="42" y="64" width="16" height="16" rx="4.2" fill="#2DD4BF"/>
  <rect x="64" y="64" width="16" height="16" rx="4.2" fill="#818CF8"/>
  <rect x="6.75" y="6.75" width="86.5" height="86.5" rx="20.25" fill="none" stroke="#FFFFFF" stroke-opacity="0.28" stroke-width="1.5"/>
</svg>)SVG";
    }
    if (id == "safari") {
        QByteArray ticks;
        for (int i = 0; i < 16; ++i) {
            const char* y2 = (i % 2 == 0) ? "21.5" : "19.5";
            const char* sw = (i % 2 == 0) ? "1.8" : "1.1";
            ticks += QString(R"SVG(<line x1="50" y1="16.5" x2="50" y2="%1" stroke="#FFFFFF" stroke-opacity="0.85" stroke-width="%2" stroke-linecap="round" transform="rotate(%3 50 50)"/>)SVG")
                .arg(y2).arg(sw).arg(i * 22.5).toUtf8();
        }
        return R"SVG(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100">
  <defs>
    <radialGradient id="ico-saf-dial" cx="50%" cy="35%" r="60%">
      <stop offset="0%" stop-color="#38BDF8"/>
      <stop offset="55%" stop-color="#0284C7"/>
      <stop offset="100%" stop-color="#1D4ED8"/>
    </radialGradient>
  </defs>
  <rect x="6" y="6" width="88" height="88" rx="21" fill="#FFFFFF"/>
  <circle cx="50" cy="50" r="37" fill="url(#ico-saf-dial)"/>
  <circle cx="50" cy="50" r="33" fill="none" stroke="#FFFFFF" stroke-opacity="0.35" stroke-width="1"/>
  )SVG" + ticks + R"SVG(
  <g transform="rotate(42 50 50)">
    <polygon points="50,20 56,50 44,50" fill="#EF4444"/>
    <polygon points="50,80 56,50 44,50" fill="#F8FAFC"/>
    <circle cx="50" cy="50" r="3" fill="#CBD5E1"/>
  </g>
  <rect x="6.75" y="6.75" width="86.5" height="86.5" rx="20.25" fill="none" stroke="#000000" stroke-opacity="0.08" stroke-width="1.5"/>
</svg>)SVG";
    }
    if (id == "messages") {
        return R"SVG(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100">
  <defs>
    <linearGradient id="ico-msg-bg" x1="0" y1="0" x2="0" y2="1">
      <stop offset="0%" stop-color="#65F27C"/>
      <stop offset="100%" stop-color="#16A34A"/>
    </linearGradient>
  </defs>
  <rect x="6" y="6" width="88" height="88" rx="21" fill="url(#ico-msg-bg)"/>
  <path d="M50,24 C32.3,24 18,35.6 18,50 C18,58.2 22.7,65.5 30,70.2 L26,80 L38.2,74.2 C41.9,75.3 45.9,76 50,76 C67.7,76 82,64.4 82,50 C82,35.6 67.7,24 50,24 Z" fill="#FFFFFF"/>
  <rect x="6.75" y="6.75" width="86.5" height="86.5" rx="20.25" fill="none" stroke="#FFFFFF" stroke-opacity="0.35" stroke-width="1.5"/>
</svg>)SVG";
    }
    if (id == "mail") {
        return R"SVG(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100">
  <defs>
    <linearGradient id="ico-mail-bg" x1="0" y1="0" x2="0" y2="1">
      <stop offset="0%" stop-color="#38BDF8"/>
      <stop offset="100%" stop-color="#0284C7"/>
    </linearGradient>
  </defs>
  <rect x="6" y="6" width="88" height="88" rx="21" fill="url(#ico-mail-bg)"/>
  <rect x="18" y="29" width="64" height="43" rx="6" fill="#FFFFFF"/>
  <path d="M19,31 L50,54 L81,31" fill="none" stroke="#0284C7" stroke-width="3.2" stroke-linecap="round" stroke-linejoin="round"/>
  <path d="M20,70 L39,52 M80,70 L61,52" stroke="#BAE6FD" stroke-width="2.5" stroke-linecap="round"/>
  <rect x="6.75" y="6.75" width="86.5" height="86.5" rx="20.25" fill="none" stroke="#FFFFFF" stroke-opacity="0.35" stroke-width="1.5"/>
</svg>)SVG";
    }
    if (id == "notes") {
        return R"SVG(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100">
  <defs>
    <linearGradient id="ico-notes-top" x1="0" y1="0" x2="0" y2="1">
      <stop offset="0%" stop-color="#FACC15"/>
      <stop offset="100%" stop-color="#EAB308"/>
    </linearGradient>
  </defs>
  <rect x="6" y="6" width="88" height="88" rx="21" fill="#FEFCE8"/>
  <path d="M6,27 C6,15.4 15.4,6 27,6 H73 C84.6,6 94,15.4 94,27 V31 H6 Z" fill="url(#ico-notes-top)"/>
  <line x1="6" y1="33" x2="94" y2="33" stroke="#D4D4D8" stroke-dasharray="3 3" stroke-width="1.5"/>
  <line x1="16" y1="46" x2="84" y2="46" stroke="#CBD5E1" stroke-width="2.5" stroke-linecap="round"/>
  <line x1="16" y1="59" x2="84" y2="59" stroke="#CBD5E1" stroke-width="2.5" stroke-linecap="round"/>
  <line x1="16" y1="72" x2="84" y2="72" stroke="#CBD5E1" stroke-width="2.5" stroke-linecap="round"/>
  <line x1="16" y1="83" x2="62" y2="83" stroke="#CBD5E1" stroke-width="2.5" stroke-linecap="round"/>
  <rect x="6.75" y="6.75" width="86.5" height="86.5" rx="20.25" fill="none" stroke="#FFFFFF" stroke-opacity="0.45" stroke-width="1.5"/>
</svg>)SVG";
    }
    if (id == "photos") {
        return R"SVG(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100">
  <rect x="6" y="6" width="88" height="88" rx="21" fill="#FFFFFF"/>
  <rect x="43" y="17" width="14" height="26" rx="7" fill="#F97316" fill-opacity="0.92" transform="rotate(0 50 50)"/>
  <rect x="43" y="17" width="14" height="26" rx="7" fill="#FACC15" fill-opacity="0.92" transform="rotate(45 50 50)"/>
  <rect x="43" y="17" width="14" height="26" rx="7" fill="#84CC16" fill-opacity="0.92" transform="rotate(90 50 50)"/>
  <rect x="43" y="17" width="14" height="26" rx="7" fill="#10B981" fill-opacity="0.92" transform="rotate(135 50 50)"/>
  <rect x="43" y="17" width="14" height="26" rx="7" fill="#06B6D4" fill-opacity="0.92" transform="rotate(180 50 50)"/>
  <rect x="43" y="17" width="14" height="26" rx="7" fill="#3B82F6" fill-opacity="0.92" transform="rotate(225 50 50)"/>
  <rect x="43" y="17" width="14" height="26" rx="7" fill="#8B5CF6" fill-opacity="0.92" transform="rotate(270 50 50)"/>
  <rect x="43" y="17" width="14" height="26" rx="7" fill="#EF4444" fill-opacity="0.92" transform="rotate(315 50 50)"/>
  <rect x="6.75" y="6.75" width="86.5" height="86.5" rx="20.25" fill="none" stroke="#000000" stroke-opacity="0.08" stroke-width="1.5"/>
</svg>)SVG";
    }
    if (id == "music") {
        return R"SVG(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100">
  <defs>
    <linearGradient id="ico-mus-bg" x1="0" y1="0" x2="0" y2="1">
      <stop offset="0%" stop-color="#FB7185"/>
      <stop offset="100%" stop-color="#E11D48"/>
    </linearGradient>
  </defs>
  <rect x="6" y="6" width="88" height="88" rx="21" fill="url(#ico-mus-bg)"/>
  <path d="M41,66 V31 L71,24 V59" fill="none" stroke="#FFFFFF" stroke-width="5.5" stroke-linecap="round" stroke-linejoin="round"/>
  <path d="M41,37 L71,30" stroke="#FFFFFF" stroke-width="6" stroke-linecap="round"/>
  <ellipse cx="34.5" cy="67" rx="8.5" ry="6.5" transform="rotate(-18 34.5 67)" fill="#FFFFFF"/>
  <ellipse cx="64.5" cy="60" rx="8.5" ry="6.5" transform="rotate(-18 64.5 60)" fill="#FFFFFF"/>
  <rect x="6.75" y="6.75" width="86.5" height="86.5" rx="20.25" fill="none" stroke="#FFFFFF" stroke-opacity="0.35" stroke-width="1.5"/>
</svg>)SVG";
    }
    if (id == "terminal") {
        return R"SVG(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100">
  <defs>
    <linearGradient id="ico-term-rim" x1="0" y1="0" x2="0" y2="1">
      <stop offset="0%" stop-color="#E4E4E7"/>
      <stop offset="100%" stop-color="#71717A"/>
    </linearGradient>
    <linearGradient id="ico-term-scr" x1="0" y1="0" x2="0" y2="1">
      <stop offset="0%" stop-color="#27272A"/>
      <stop offset="100%" stop-color="#09090B"/>
    </linearGradient>
  </defs>
  <rect x="6" y="6" width="88" height="88" rx="21" fill="url(#ico-term-rim)"/>
  <rect x="11" y="11" width="78" height="78" rx="16.5" fill="url(#ico-term-scr)"/>
  <path d="M25,35 L39,46 L25,57" fill="none" stroke="#F4F4F5" stroke-width="5.5" stroke-linecap="round" stroke-linejoin="round"/>
  <rect x="44" y="54" width="22" height="5" rx="2" fill="#F4F4F5"/>
</svg>)SVG";
    }
    if (id == "calculator") {
        QByteArray dots;
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 4; ++c) {
                const char* col = (c == 3) ? "#FF9F0A" : (r == 0 && c < 3 ? "#636366" : "#3A3A3C");
                dots += QString(R"SVG(<circle cx="%1" cy="%2" r="6.4" fill="%3"/>)SVG")
                    .arg(25.0 + c * 16.6, 0, 'f', 1)
                    .arg(47.0 + r * 16.5, 0, 'f', 1)
                    .arg(col).toUtf8();
            }
        }
        return R"SVG(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100">
  <rect x="6" y="6" width="88" height="88" rx="21" fill="#1C1C1E"/>
  <rect x="18" y="16" width="64" height="17" rx="5" fill="#2C2C2E"/>
  <text x="76" y="29" text-anchor="end" fill="#FFFFFF" font-size="13" font-weight="600" font-family="sans-serif">42</text>
  )SVG" + dots + R"SVG(
  <rect x="6.75" y="6.75" width="86.5" height="86.5" rx="20.25" fill="none" stroke="#FFFFFF" stroke-opacity="0.2" stroke-width="1.5"/>
</svg>)SVG";
    }
    if (id == "preview") {
        return R"SVG(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100">
  <defs>
    <linearGradient id="ico-prv-bg" x1="0" y1="0" x2="0" y2="1">
      <stop offset="0%" stop-color="#60A5FA"/>
      <stop offset="100%" stop-color="#2563EB"/>
    </linearGradient>
  </defs>
  <rect x="6" y="6" width="88" height="88" rx="21" fill="url(#ico-prv-bg)"/>
  <rect x="20" y="22" width="52" height="56" rx="6" fill="#FFFFFF"/>
  <circle cx="38" cy="39" r="6" fill="#FBBF24"/>
  <path d="M24,68 L41,47 L53,61 L61,51 L68,68 Z" fill="#10B981"/>
  <circle cx="67" cy="64" r="14" fill="#E0F2FE" fill-opacity="0.78" stroke="#F8FAFC" stroke-width="3.5"/>
  <line x1="77" y1="74" x2="86" y2="83" stroke="#E2E8F0" stroke-width="5.5" stroke-linecap="round"/>
  <rect x="6.75" y="6.75" width="86.5" height="86.5" rx="20.25" fill="none" stroke="#FFFFFF" stroke-opacity="0.3" stroke-width="1.5"/>
</svg>)SVG";
    }
    if (id == "liquidglass") {
        return R"SVG(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100">
  <defs>
    <linearGradient id="ico-lg-bg" x1="0" y1="0" x2="1" y2="1">
      <stop offset="0%" stop-color="#123026"/>
      <stop offset="50%" stop-color="#2B5B37"/>
      <stop offset="100%" stop-color="#B8A04A"/>
    </linearGradient>
    <linearGradient id="ico-lg-lens" x1="0" y1="0" x2="1" y2="1">
      <stop offset="0%" stop-color="#FFFFFF" stop-opacity="0.85"/>
      <stop offset="45%" stop-color="#BAE6FD" stop-opacity="0.28"/>
      <stop offset="100%" stop-color="#FDE68A" stop-opacity="0.72"/>
    </linearGradient>
  </defs>
  <rect x="6" y="6" width="88" height="88" rx="21" fill="url(#ico-lg-bg)"/>
  <rect x="23" y="14" width="9" height="72" rx="4.5" fill="#84CC16" fill-opacity="0.55"/>
  <rect x="44" y="14" width="11" height="72" rx="5.5" fill="#FDE047" fill-opacity="0.6"/>
  <rect x="66" y="14" width="9" height="72" rx="4.5" fill="#4ADE80" fill-opacity="0.45"/>
  <rect x="15" y="32" width="70" height="36" rx="18" fill="url(#ico-lg-lens)" stroke="#FFFFFF" stroke-width="2.4"/>
  <rect x="16.5" y="33.5" width="67" height="33" rx="16.5" fill="none" stroke="#38BDF8" stroke-opacity="0.65" stroke-width="1"/>
  <ellipse cx="38" cy="41" rx="16" ry="3.5" fill="#FFFFFF" fill-opacity="0.7"/>
</svg>)SVG";
    }
    if (id == "settings") {
        return R"SVG(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100">
  <defs>
    <linearGradient id="ico-set-bg" x1="0" y1="0" x2="0" y2="1">
      <stop offset="0%" stop-color="#D4D4D8"/>
      <stop offset="100%" stop-color="#71717A"/>
    </linearGradient>
  </defs>
  <rect x="6" y="6" width="88" height="88" rx="21" fill="url(#ico-set-bg)"/>
  <circle cx="50" cy="50" r="28" fill="#27272A"/>
  <circle cx="50" cy="50" r="21" fill="none" stroke="#E4E4E7" stroke-width="6.5" stroke-dasharray="6.5 4.2"/>
  <circle cx="50" cy="50" r="12" fill="#52525B"/>
  <circle cx="50" cy="50" r="5" fill="#18181B"/>
  <rect x="6.75" y="6.75" width="86.5" height="86.5" rx="20.25" fill="none" stroke="#FFFFFF" stroke-opacity="0.4" stroke-width="1.5"/>
</svg>)SVG";
    }
    if (id == "trash" || id == "trash-full") {
        const bool full = (id == "trash-full");
        QByteArray paper = full ? QByteArray(R"SVG(
  <polygon points="34,26 42,14 53,22 46,28" fill="#FFFFFF" stroke="#CBD5E1" stroke-width="1"/>
  <polygon points="48,26 59,12 68,23 58,28" fill="#F1F5F9" stroke="#CBD5E1" stroke-width="1"/>
)SVG") : QByteArray();
        return R"SVG(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100">
  <defs>
    <linearGradient id="ico-tr-body" x1="0" y1="0" x2="1" y2="0">
      <stop offset="0%" stop-color="#CBD5E1" stop-opacity="0.88"/>
      <stop offset="50%" stop-color="#F8FAFC" stop-opacity="0.95"/>
      <stop offset="100%" stop-color="#94A3B8" stop-opacity="0.88"/>
    </linearGradient>
  </defs>
  <path d="M24,25 L30,84 C30.5,88 33.5,90 38,90 H62 C66.5,90 69.5,88 70,84 L76,25 Z" fill="url(#ico-tr-body)"/>
  )SVG" + paper + R"SVG(
  <ellipse cx="50" cy="25" rx="26" ry="5.5" fill="#E2E8F0" stroke="#94A3B8" stroke-width="1.5"/>
  <ellipse cx="50" cy="25" rx="21" ry="3.4" fill="#475569" fill-opacity="0.35"/>
  <line x1="38" y1="36" x2="40" y2="80" stroke="#94A3B8" stroke-opacity="0.55" stroke-width="2.5" stroke-linecap="round"/>
  <line x1="50" y1="36" x2="50" y2="80" stroke="#94A3B8" stroke-opacity="0.55" stroke-width="2.5" stroke-linecap="round"/>
  <line x1="62" y1="36" x2="60" y2="80" stroke="#94A3B8" stroke-opacity="0.55" stroke-width="2.5" stroke-linecap="round"/>
</svg>)SVG";
    }
    return appSvgMarkup("finder");
}

QByteArray fileSvgMarkup(const QString& kind, const QString& badgeText) {
    if (kind.startsWith("folder")) {
        QByteArray emblem;
        if (kind == "folder-documents") {
            emblem = R"SVG(<path d="M42,45 H54 L59,50 V69 H42 Z" fill="#0369A1" fill-opacity="0.35"/>)SVG";
        } else if (kind == "folder-downloads") {
            emblem = R"SVG(<path d="M50,45 V63 M43,56 L50,64 L57,56" fill="none" stroke="#0369A1" stroke-opacity="0.45" stroke-width="3.5" stroke-linecap="round" stroke-linejoin="round"/>)SVG";
        } else if (kind == "folder-pictures") {
            emblem = R"SVG(<g fill="#0369A1" fill-opacity="0.38"><circle cx="44" cy="51" r="3"/><polygon points="39,66 47,55 52,61 57,56 62,66"/></g>)SVG";
        } else if (kind == "folder-music") {
            emblem = R"SVG(<path d="M46,64 V48 L59,45 V61" fill="none" stroke="#0369A1" stroke-opacity="0.45" stroke-width="3" stroke-linecap="round"/>)SVG";
        } else if (kind == "folder-projects") {
            emblem = R"SVG(<path d="M42,51 L36,57 L42,63 M58,51 L64,57 L58,63 M52,49 L48,65" fill="none" stroke="#0369A1" stroke-opacity="0.45" stroke-width="2.8" stroke-linecap="round" stroke-linejoin="round"/>)SVG";
        } else if (kind == "folder-desktop") {
            emblem = R"SVG(<rect x="38" y="47" width="24" height="17" rx="2.5" fill="none" stroke="#0369A1" stroke-opacity="0.42" stroke-width="2.8"/>)SVG";
        } else if (kind == "folder-applications") {
            emblem = R"SVG(<path d="M50,45 L39,66 M50,45 L61,66 M42,60 H58" fill="none" stroke="#0369A1" stroke-opacity="0.45" stroke-width="3" stroke-linecap="round"/>)SVG";
        }
        return R"SVG(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100">
  <defs>
    <linearGradient id="ico-fld-back" x1="0" y1="0" x2="0" y2="1">
      <stop offset="0%" stop-color="#38BDF8"/>
      <stop offset="100%" stop-color="#0284C7"/>
    </linearGradient>
    <linearGradient id="ico-fld-front" x1="0" y1="0" x2="0" y2="1">
      <stop offset="0%" stop-color="#7DD3FC"/>
      <stop offset="100%" stop-color="#0EA5E9"/>
    </linearGradient>
  </defs>
  <path d="M8,24 C8,19.5 11.5,16 16,16 H35 C38,16 40.2,17.4 42,19.6 L45.5,24 H84 C88.5,24 92,27.5 92,32 V36 H8 V24 Z" fill="url(#ico-fld-back)"/>
  <rect x="8" y="29" width="84" height="56" rx="8" fill="url(#ico-fld-front)"/>
  <line x1="10" y1="30.5" x2="90" y2="30.5" stroke="#FFFFFF" stroke-opacity="0.55" stroke-width="1.5"/>
  )SVG" + emblem + R"SVG(
</svg>)SVG";
    }
    if (kind == "disk") {
        return R"SVG(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100">
  <defs>
    <linearGradient id="ico-hd-top" x1="0" y1="0" x2="1" y2="1">
      <stop offset="0%" stop-color="#F4F4F5"/>
      <stop offset="50%" stop-color="#D4D4D8"/>
      <stop offset="100%" stop-color="#A1A1AA"/>
    </linearGradient>
    <linearGradient id="ico-hd-side" x1="0" y1="0" x2="1" y2="0">
      <stop offset="0%" stop-color="#52525B"/>
      <stop offset="50%" stop-color="#A1A1AA"/>
      <stop offset="100%" stop-color="#3F3F46"/>
    </linearGradient>
    <linearGradient id="ico-hd-front" x1="0" y1="0" x2="0" y2="1">
      <stop offset="0%" stop-color="#3F3F46"/>
      <stop offset="100%" stop-color="#18181B"/>
    </linearGradient>
  </defs>
  <path d="M14,66 L20,24 C20.8,19.2 24.8,16 29.6,16 H70.4 C75.2,16 79.2,19.2 80,24 L86,66 V77 C86,82.5 81.5,87 76,87 H24 C18.5,87 14,82.5 14,77 Z" fill="url(#ico-hd-side)"/>
  <path d="M21,23 C21.8,18.8 25.4,16 29.6,16 H70.4 C74.6,16 78.2,18.8 79,23 L85.5,64 C86.2,68.2 82.8,72 78.5,72 H21.5 C17.2,72 13.8,68.2 14.5,64 Z" fill="url(#ico-hd-top)"/>
  <path d="M21.5,23.5 C22.2,19.5 25.6,17 29.6,17 H70.4 C74.4,17 77.8,19.5 78.5,23.5 L84.5,63.5 C85.1,67.2 82.1,70.5 78.3,70.5 H21.7 C17.9,70.5 14.9,67.2 15.5,63.5 Z" fill="none" stroke="#FFFFFF" stroke-opacity="0.65" stroke-width="1.2"/>
  <ellipse cx="50" cy="43" rx="14" ry="10" fill="none" stroke="#71717A" stroke-opacity="0.28" stroke-width="1.4"/>
  <circle cx="50" cy="43" r="3.2" fill="#71717A" fill-opacity="0.32"/>
  <rect x="14.5" y="72.5" width="71" height="12.5" rx="4.5" fill="url(#ico-hd-front)"/>
  <rect x="21" y="77.2" width="44" height="3.2" rx="1.6" fill="#09090B"/>
  <circle cx="75.5" cy="78.8" r="2.2" fill="#34D399"/>
  <circle cx="75.5" cy="78.8" r="3.8" fill="#34D399" fill-opacity="0.3"/>
</svg>)SVG";
    }

    QString label = badgeText;
    if (label.isEmpty()) {
        if (kind == "markdown") label = "MD";
        else if (kind == "code") label = "CODE";
        else if (kind == "json") label = "JSON";
        else if (kind == "pdf") label = "PDF";
        else if (kind == "audio") label = "M4A";
        else if (kind == "archive") label = "ZIP";
        else if (kind == "app") label = "APP";
        else label = "TXT";
    }
    const char* color = "#64748B";
    if (kind == "pdf") color = "#EF4444";
    else if (kind == "code") color = "#0EA5E9";
    else if (kind == "json") color = "#F59E0B";
    else if (kind == "markdown") color = "#6366F1";
    else if (kind == "audio") color = "#EC4899";
    else if (kind == "archive") color = "#8B5CF6";
    else if (kind == "image") color = "#10B981";

    QByteArray inner = (kind == "image")
        ? QByteArray(R"SVG(
  <rect x="24" y="34" width="48" height="36" rx="4" fill="#D1FAE5"/>
  <circle cx="36" cy="45" r="4.5" fill="#FBBF24"/>
  <polygon points="26,68 41,47 51,60 58,52 70,68" fill="#10B981"/>
)SVG")
        : QString(R"SVG(
  <line x1="25" y1="38" x2="68" y2="38" stroke="#CBD5E1" stroke-width="3" stroke-linecap="round"/>
  <line x1="25" y1="48" x2="70" y2="48" stroke="#E2E8F0" stroke-width="3" stroke-linecap="round"/>
  <line x1="25" y1="58" x2="58" y2="58" stroke="#E2E8F0" stroke-width="3" stroke-linecap="round"/>
  <rect x="24" y="68" width="48" height="15" rx="3.5" fill="%1"/>
  <text x="48" y="79" text-anchor="middle" fill="#FFFFFF" font-size="9.5" font-weight="700" font-family="sans-serif">%2</text>
)SVG").arg(color, label.left(5).toHtmlEscaped()).toUtf8();

    return R"SVG(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100">
  <path d="M22,10 H62 L80,28 V86 C80,89.3 77.3,92 74,92 H22 C18.7,92 16,89.3 16,86 V16 C16,12.7 18.7,10 22,10 Z" fill="#FFFFFF"/>
  <path d="M62,10 V28 H80 Z" fill="#E2E8F0"/>
  <path d="M22,10 H62 L80,28 V86 C80,89.3 77.3,92 74,92 H22 C18.7,92 16,89.3 16,86 V16 C16,12.7 18.7,10 22,10 Z" fill="none" stroke="#CBD5E1" stroke-width="1.5"/>
  )SVG" + inner + R"SVG(
</svg>)SVG";
}

} // namespace

QPixmap Icons::appPixmap(const QString& id, int size, double dpr) {
    if (id == "finder") {
        const QImage logoImg = loadChapriLogoImage();
        if (!logoImg.isNull()) {
            const QString fullKey = QString("app:finder-png@%1x%2").arg(size).arg(dpr, 0, 'f', 2);
            auto it = pixmapCache().constFind(fullKey);
            if (it != pixmapCache().cend()) return it.value();

            const int px = qMax(1, static_cast<int>(std::lround(size * dpr)));
            QPixmap pm(px, px);
            pm.fill(Qt::transparent);
            pm.setDevicePixelRatio(dpr);
            QPainter p(&pm);
            p.setRenderHint(QPainter::Antialiasing, true);
            p.setRenderHint(QPainter::SmoothPixmapTransform, true);
            const double pad = size * 0.06;
            const QRectF sq(pad, pad, size - pad * 2.0, size - pad * 2.0);
            const double rad = size * 0.21;
            QLinearGradient bg(sq.topLeft(), sq.bottomRight());
            bg.setColorAt(0.0, QColor("#1E293B"));
            bg.setColorAt(0.55, QColor("#0F172A"));
            bg.setColorAt(1.0, QColor("#020617"));
            p.setPen(Qt::NoPen);
            p.setBrush(bg);
            p.drawRoundedRect(sq, rad, rad);

            const double inset = size * 0.14;
            QRectF logoR(inset, inset, size - inset * 2.0, size - inset * 2.0);
            p.drawImage(logoR, logoImg);

            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(QColor(255, 255, 255, 85), qMax(1.0, size * 0.018)));
            p.drawRoundedRect(sq.adjusted(0.5, 0.5, -0.5, -0.5), rad, rad);
            p.end();
            pixmapCache().insert(fullKey, pm);
            return pm;
        }
    }
    return renderSvgString("app:" + id, appSvgMarkup(id), size, dpr);
}

QIcon Icons::appIcon(const QString& id, int size) {
    return QIcon(appPixmap(id, size, 1.0));
}

QPixmap Icons::filePixmap(const QString& kind, int size, const QString& badgeText, double dpr) {
    return renderSvgString("file:" + kind + ":" + badgeText, fileSvgMarkup(kind, badgeText), size, dpr);
}

QPixmap Icons::chapriLogoPixmap(int size, const QColor& tint, double dpr) {
    const QImage logoImg = loadChapriLogoImage();
    if (!logoImg.isNull()) {
        const QString fullKey = QString("chapri-logo:%1@%2x%3").arg(tint.name(QColor::HexArgb)).arg(size).arg(dpr, 0, 'f', 2);
        auto it = pixmapCache().constFind(fullKey);
        if (it != pixmapCache().cend()) return it.value();

        const int px = qMax(1, static_cast<int>(std::lround(size * dpr)));
        QPixmap pm(px, px);
        pm.fill(Qt::transparent);
        pm.setDevicePixelRatio(dpr);
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);
        p.drawImage(QRectF(0, 0, size, size), logoImg);
        p.end();
        pixmapCache().insert(fullKey, pm);
        return pm;
    }

    const QColor c = tint.isValid() ? tint : QColor("#E4E4E7");
    const QString hex = c.name(QColor::HexRgb);
    const double op = c.alphaF();
    return renderSvgString(QString("chapri-svg:%1:%2").arg(hex).arg(op, 0, 'f', 2),
                           chapriCsFallbackSvg(hex, op), size, dpr);
}

QString Icons::fileKindForPath(const QString& path) {
    QFileInfo fi(path);
    if (path == "/") return "disk";
    if (fi.isDir()) {
        const QString name = fi.fileName().toLower();
        if (name == "desktop") return "folder-desktop";
        if (name == "documents") return "folder-documents";
        if (name == "downloads") return "folder-downloads";
        if (name == "pictures") return "folder-pictures";
        if (name == "music") return "folder-music";
        if (name == "projects" || name == "shader sketches") return "folder-projects";
        if (name == "applications") return "folder-applications";
        return "folder";
    }
    const QString ext = fi.suffix().toLower();
    if (ext == "md" || ext == "markdown") return "markdown";
    if (ext == "json" || ext == "conf") return "json";
    if (ext == "pdf") return "pdf";
    if (ext == "png" || ext == "jpg" || ext == "jpeg" || ext == "webp" || ext == "svg") return "image";
    if (ext == "mp3" || ext == "m4a" || ext == "wav" || ext == "ogg" || ext == "flac") return "audio";
    if (ext == "zip" || ext == "tar" || ext == "gz" || ext == "xz" || ext == "deb") return "archive";
    if (ext == "glsl" || ext == "cpp" || ext == "h" || ext == "hpp" || ext == "c" || ext == "py" ||
        ext == "sh" || ext == "ts" || ext == "tsx" || ext == "js" || ext == "html" || ext == "css") {
        return "code";
    }
    if (ext == "desktop") return "app";
    return "txt";
}

QString Icons::badgeForPath(const QString& path) {
    const QString ext = QFileInfo(path).suffix().toUpper();
    if (ext.isEmpty()) return {};
    return ext.left(5);
}

} // namespace chapri
