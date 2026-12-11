#include "WallpaperRenderer.h"

#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QRadialGradient>

#include <cmath>
#include <cstdint>

namespace chapri {

namespace {

constexpr double kPi = 3.14159265358979323846;

class Mulberry32 {
public:
    explicit Mulberry32(uint32_t seed) : state_(seed) {}
    double next() {
        state_ += 0x6D2B79F5u;
        uint32_t t = (state_ ^ (state_ >> 15)) * (1u | state_);
        t ^= t + (t ^ (t >> 7)) * (61u | t);
        return static_cast<double>((t ^ (t >> 14)) >> 0) / 4294967296.0;
    }
private:
    uint32_t state_;
};

void drawCrimson(QPainter& p, int w, int h) {
    const double f = w;
    const double b = h;

    QLinearGradient base(0, 0, f, b * 0.85);
    base.setColorAt(0.0, QColor("#030203"));
    base.setColorAt(0.38, QColor("#0b0304"));
    base.setColorAt(0.68, QColor("#3d0407"));
    base.setColorAt(1.0, QColor("#1c0204"));
    p.fillRect(0, 0, w, h, base);

    QRadialGradient glow(f * 0.78, b * 0.58, f * 0.55, f * 0.82, b * 0.62);
    glow.setColorAt(0.0, QColor(225, 29, 29, 184));
    glow.setColorAt(0.45, QColor(153, 18, 18, 122));
    glow.setColorAt(0.80, QColor(69, 10, 10, 46));
    glow.setColorAt(1.0, QColor(0, 0, 0, 0));
    p.fillRect(0, 0, w, h, glow);

    struct Ribbon {
        double xTop, xBot, c1, c2;
        const char* s0;
        const char* s1;
        const char* s2;
        QColor edge;
        double edgeW;
    };

    const Ribbon ribbons[] = {
        {0.17, 0.08, 0.09, 0.34, "#100b0c", "#020202", "#1f0608", QColor(255, 255, 255, 107), 1.8},
        {0.31, 0.29, 0.23, 0.56, "#181012", "#040304", "#45070b", QColor(255, 240, 240, 140), 2.2},
        {0.44, 0.53, 0.41, 0.66, "#2a0709", "#050203", "#7f1014", QColor(255, 245, 245, 158), 2.6},
        {0.56, 0.84, 0.54, 0.74, "#7f1d1d", "#140305", "#dc2626", QColor(255, 225, 220, 173), 2.4},
        {0.69, 1.04, 0.68, 0.92, "#b91c1c", "#260407", "#ef4444", QColor(255, 210, 200, 133), 2.0},
    };

    p.setRenderHint(QPainter::Antialiasing, true);
    for (const auto& s : ribbons) {
        QPainterPath fillPath;
        fillPath.moveTo(f * s.xTop, -20.0);
        fillPath.cubicTo(f * s.c1, b * 0.28, f * s.c2, b * 0.62, f * s.xBot, b + 20.0);
        fillPath.lineTo(f + 60.0, b + 20.0);
        fillPath.lineTo(f + 60.0, -20.0);
        fillPath.closeSubpath();

        // Soft drop shadow left of curve
        for (int pass = 4; pass >= 1; --pass) {
            QPainterPath shadowPath;
            const double off = -pass * 6.5;
            shadowPath.moveTo(f * s.xTop + off, -20.0);
            shadowPath.cubicTo(f * s.c1 + off, b * 0.28, f * s.c2 + off, b * 0.62, f * s.xBot + off, b + 20.0);
            p.strokePath(shadowPath, QPen(QColor(0, 0, 0, 52), pass * 9.0, Qt::SolidLine, Qt::RoundCap));
        }

        QLinearGradient grad(f * s.xTop - 120.0, 0.0, f * s.xBot + 220.0, b);
        grad.setColorAt(0.0, QColor(s.s0));
        grad.setColorAt(0.45, QColor(s.s1));
        grad.setColorAt(1.0, QColor(s.s2));
        p.fillPath(fillPath, grad);

        QPainterPath edgePath;
        edgePath.moveTo(f * s.xTop, -20.0);
        edgePath.cubicTo(f * s.c1, b * 0.28, f * s.c2, b * 0.62, f * s.xBot, b + 20.0);
        p.strokePath(edgePath, QPen(s.edge, s.edgeW, Qt::SolidLine, Qt::RoundCap));
    }
}

void drawTahoe(QPainter& p, int w, int h) {
    const double f = w;
    const double b = h;
    QLinearGradient bg(0, 0, f, b);
    bg.setColorAt(0.0, QColor("#04122b"));
    bg.setColorAt(0.42, QColor("#0b386b"));
    bg.setColorAt(0.75, QColor("#0c7fb5"));
    bg.setColorAt(1.0, QColor("#08264f"));
    p.fillRect(0, 0, w, h, bg);

    struct Wave { double y, amp, freq; QColor c1, c2; };
    const Wave waves[] = {
        {0.26, 0.11, 1.8, QColor(56, 189, 248, 115), QColor(14, 165, 233, 5)},
        {0.44, 0.14, 1.4, QColor(125, 211, 252, 107), QColor(3, 105, 161, 13)},
        {0.62, 0.12, 2.1, QColor(34, 211, 238, 89), QColor(8, 47, 73, 20)},
        {0.78, 0.09, 1.6, QColor(186, 230, 253, 82), QColor(12, 74, 110, 10)},
    };
    p.setRenderHint(QPainter::Antialiasing, true);
    for (int idx = 0; idx < 4; ++idx) {
        const auto& s = waves[idx];
        QLinearGradient wg(0, b * (s.y - 0.2), 0, b * (s.y + 0.35));
        wg.setColorAt(0.0, s.c1);
        wg.setColorAt(1.0, s.c2);

        QPainterPath fillPath;
        fillPath.moveTo(0, b);
        QPainterPath strokePath;
        for (int n = 0; n <= w; n += 16) {
            double o = static_cast<double>(n) / f;
            double j = b * s.y + std::sin(o * kPi * s.freq + idx * 1.1) * (b * s.amp) +
                       std::cos(o * kPi * 2.5 - idx * 0.7) * (b * 0.04);
            fillPath.lineTo(n, j);
            if (n == 0) strokePath.moveTo(n, j);
            else strokePath.lineTo(n, j);
        }
        fillPath.lineTo(f, b);
        fillPath.closeSubpath();
        p.fillPath(fillPath, wg);
        p.strokePath(strokePath, QPen(QColor(224, 242, 254, 87), 2.0));
    }

    QRadialGradient g(f * 0.72, b * 0.28, f * 0.45);
    g.setColorAt(0.0, QColor(224, 242, 254, 97));
    g.setColorAt(0.5, QColor(56, 189, 248, 31));
    g.setColorAt(1.0, QColor(0, 0, 0, 0));
    p.fillRect(0, 0, w, h, g);
}

void drawBamboo(QPainter& p, int w, int h) {
    const double f = w;
    const double b = h;
    Mulberry32 rng(4207);

    QLinearGradient bg(0, 0, f, b);
    bg.setColorAt(0.0, QColor("#131d0e"));
    bg.setColorAt(0.35, QColor("#253618"));
    bg.setColorAt(0.70, QColor("#3c4e22"));
    bg.setColorAt(1.0, QColor("#1d2712"));
    p.fillRect(0, 0, w, h, bg);

    QRadialGradient sun(f * 0.62, b * 0.35, f * 0.72, f * 0.68, b * 0.16);
    sun.setColorAt(0.0, QColor(254, 240, 165, 133));
    sun.setColorAt(0.35, QColor(202, 185, 86, 64));
    sun.setColorAt(0.70, QColor(95, 122, 46, 31));
    sun.setColorAt(1.0, QColor(18, 28, 12, 0));
    p.fillRect(0, 0, w, h, sun);

    p.setRenderHint(QPainter::Antialiasing, true);
    for (int i = 0; i < 42; ++i) {
        double nx = rng.next() * f;
        double oy = rng.next() * b * 0.85;
        double r = (28.0 + rng.next() * 85.0) * (f / 1440.0);
        bool warm = rng.next() > 0.35;
        QRadialGradient bk(nx, oy, r);
        bk.setColorAt(0.0, warm ? QColor(248, 232, 145, 46) : QColor(148, 194, 82, 36));
        bk.setColorAt(1.0, QColor(0, 0, 0, 0));
        p.fillRect(QRectF(nx - r, oy - r, r * 2.0, r * 2.0), bk);
    }

    struct Layer { int count; double minW, maxW, alpha; int hue, light; };
    const Layer layers[] = {
        {26, 8, 18, 0.42, 78, 26},
        {18, 18, 34, 0.72, 74, 38},
        {10, 34, 62, 0.94, 68, 48},
    };
    for (int li = 0; li < 3; ++li) {
        const auto& L = layers[li];
        for (int o = 0; o < L.count; ++o) {
            double x = (static_cast<double>(o) / L.count) * f + (rng.next() - 0.5) * (f / L.count) * 1.1;
            double sway = (rng.next() - 0.5) * f * 0.08;
            double bw = (L.minW + rng.next() * (L.maxW - L.minW)) * (f / 1440.0);
            bool lit = (x > f * 0.32 && x < f * 0.88 && rng.next() > 0.25);

            p.save();
            p.setOpacity(L.alpha);
            int T = lit ? 18 : 0;
            QLinearGradient cg(x - bw * 0.5, 0, x + bw * 0.5, 0);
            cg.setColorAt(0.0, QColor::fromHsl(L.hue - 8, 92, qBound(0, (L.light - 14) * 255 / 100, 255)));
            cg.setColorAt(0.28, QColor::fromHsl(L.hue, 112, qBound(0, (L.light + 10 + T) * 255 / 100, 255)));
            cg.setColorAt(0.60, QColor::fromHsl(L.hue + 6, 97, qBound(0, (L.light + T * 4 / 10) * 255 / 100, 255)));
            cg.setColorAt(1.0, QColor::fromHsl(L.hue - 10, 82, qBound(0, (L.light - 18) * 255 / 100, 255)));

            QPainterPath culm;
            culm.moveTo(x - bw * 0.5, -20);
            culm.lineTo(x + bw * 0.5, -20);
            culm.lineTo(x + sway + bw * 0.56, b + 20);
            culm.lineTo(x + sway - bw * 0.56, b + 20);
            culm.closeSubpath();
            p.fillPath(culm, cg);

            double segH = b * (0.16 + rng.next() * 0.09);
            double cy = rng.next() * segH;
            while (cy < b) {
                double t = cy / b;
                double cx = x + sway * t;
                double cw = bw * (1.0 + t * 0.12);
                double lw = qMax(1.5, bw * 0.08);
                p.setPen(QPen(QColor(22, 30, 12, static_cast<int>((0.45 + li * 0.15) * 255)), lw));
                p.drawLine(QPointF(cx - cw * 0.52, cy), QPointF(cx + cw * 0.52, cy));
                double lw2 = qMax(1.0, bw * 0.045);
                p.setPen(QPen(QColor(235, 228, 158, lit ? 102 : 41), lw2));
                p.drawLine(QPointF(cx - cw * 0.48, cy + lw * 1.1), QPointF(cx + cw * 0.48, cy + lw * 1.1));
                cy += segH * (0.9 + rng.next() * 0.25);
            }

            if (li >= 1 && rng.next() > 0.35) {
                int leaves = 3 + static_cast<int>(rng.next() * 4.0);
                double ly = b * (0.12 + rng.next() * 0.55);
                double lx = x + (ly / b) * sway;
                for (int k = 0; k < leaves; ++k) {
                    double rot = (rng.next() > 0.5 ? 1.0 : -1.0) * (0.3 + rng.next() * 0.85) * 180.0 / kPi;
                    double G = (45.0 + rng.next() * 70.0) * (f / 1440.0);
                    p.save();
                    p.translate(lx, ly);
                    p.rotate(rot);
                    QPainterPath leaf;
                    leaf.moveTo(0, 0);
                    leaf.quadTo(G * 0.5, -G * 0.14, G, 0);
                    leaf.quadTo(G * 0.5, G * 0.14, 0, 0);
                    p.fillPath(leaf, lit ? QColor(163, 198, 72, 166) : QColor(62, 88, 34, 184));
                    p.restore();
                }
            }
            p.restore();
        }
    }

    QLinearGradient floorMist(0, b * 0.76, 0, b);
    floorMist.setColorAt(0.0, QColor(30, 38, 18, 0));
    floorMist.setColorAt(0.55, QColor(72, 66, 44, 115));
    floorMist.setColorAt(1.0, QColor(26, 28, 18, 209));
    p.fillRect(QRectF(0, b * 0.76, f, b * 0.24), floorMist);

    p.save();
    p.setCompositionMode(QPainter::CompositionMode_Screen);
    for (int r = 0; r < 5; ++r) {
        double nx = f * (0.28 + r * 0.13);
        QLinearGradient ray(nx, 0, nx - f * 0.22, b);
        ray.setColorAt(0.0, QColor(255, 244, 180, 33));
        ray.setColorAt(0.60, QColor(218, 210, 120, 13));
        ray.setColorAt(1.0, QColor(0, 0, 0, 0));
        QPainterPath rp;
        rp.moveTo(nx, 0);
        rp.lineTo(nx + f * 0.09, 0);
        rp.lineTo(nx - f * 0.15, b);
        rp.lineTo(nx - f * 0.26, b);
        rp.closeSubpath();
        p.fillPath(rp, ray);
    }
    p.restore();
}

void drawSequoia(QPainter& p, int w, int h) {
    const double f = w;
    const double b = h;
    QLinearGradient bg(0, 0, 0, b);
    bg.setColorAt(0.0, QColor("#0f2027"));
    bg.setColorAt(0.32, QColor("#284b4e"));
    bg.setColorAt(0.58, QColor("#d97706"));
    bg.setColorAt(0.76, QColor("#fbbf24"));
    bg.setColorAt(1.0, QColor("#10251e"));
    p.fillRect(0, 0, w, h, bg);

    QRadialGradient sun(f * 0.56, b * 0.42, f * 0.38);
    sun.setColorAt(0.0, QColor(255, 247, 205, 217));
    sun.setColorAt(0.25, QColor(251, 191, 36, 107));
    sun.setColorAt(1.0, QColor(217, 119, 6, 0));
    p.fillRect(0, 0, w, h, sun);

    struct Ridge { double base, amp; const char* color; double seed; };
    const Ridge ridges[] = {
        {0.52, 0.11, "#2b4a42", 11},
        {0.63, 0.09, "#1d3a33", 22},
        {0.75, 0.08, "#132a24", 33},
        {0.86, 0.06, "#0a1915", 44},
    };
    p.setRenderHint(QPainter::Antialiasing, true);
    for (const auto& s : ridges) {
        QPainterPath rp;
        rp.moveTo(0, b);
        for (int n = 0; n <= w; n += 16) {
            double R = static_cast<double>(n) / f;
            double N = b * s.base - std::sin(R * 5.2 + s.seed) * b * s.amp -
                       std::cos(R * 11.4 + s.seed * 2.0) * b * s.amp * 0.35;
            rp.lineTo(n, N);
        }
        rp.lineTo(f, b);
        rp.closeSubpath();
        p.fillPath(rp, QColor(s.color));
    }
}

void drawSonoma(QPainter& p, int w, int h) {
    const double f = w;
    const double b = h;
    QLinearGradient bg(0, 0, f, b);
    bg.setColorAt(0.0, QColor("#1e1b4b"));
    bg.setColorAt(0.38, QColor("#4c1d95"));
    bg.setColorAt(0.68, QColor("#db2777"));
    bg.setColorAt(1.0, QColor("#f97316"));
    p.fillRect(0, 0, w, h, bg);

    QRadialGradient glow(f * 0.35, b * 0.35, f * 0.55);
    glow.setColorAt(0.0, QColor(253, 186, 116, 115));
    glow.setColorAt(0.50, QColor(192, 132, 252, 46));
    glow.setColorAt(1.0, QColor(0, 0, 0, 0));
    p.fillRect(0, 0, w, h, glow);

    struct Ridge { double y; QColor col; double phase; };
    const Ridge ridges[] = {
        {0.56, QColor(49, 46, 129, 166), 0.4},
        {0.68, QColor(30, 27, 75, 199), 1.9},
        {0.81, QColor(15, 23, 42, 235), 3.1},
    };
    p.setRenderHint(QPainter::Antialiasing, true);
    for (const auto& s : ridges) {
        QPainterPath rp;
        rp.moveTo(0, b);
        for (int n = 0; n <= w; n += 16) {
            double R = static_cast<double>(n) / f;
            double N = b * s.y + std::sin(R * kPi * 2.0 + s.phase) * b * 0.08;
            rp.lineTo(n, N);
        }
        rp.lineTo(f, b);
        rp.closeSubpath();
        p.fillPath(rp, s.col);
    }
}

void drawObsidian(QPainter& p, int w, int h) {
    const double f = w;
    const double b = h;
    QLinearGradient bg(0, 0, f, b);
    bg.setColorAt(0.0, QColor("#05070c"));
    bg.setColorAt(0.5, QColor("#0f172a"));
    bg.setColorAt(1.0, QColor("#1e1b4b"));
    p.fillRect(0, 0, w, h, bg);

    struct Wash { double x, y, r; QColor c; };
    const Wash washes[] = {
        {0.25, 0.28, 0.45, QColor(99, 102, 241, 61)},
        {0.76, 0.68, 0.50, QColor(14, 165, 233, 46)},
        {0.55, 0.18, 0.35, QColor(236, 72, 153, 31)},
    };
    for (const auto& y : washes) {
        QRadialGradient rg(f * y.x, b * y.y, f * y.r);
        rg.setColorAt(0.0, y.c);
        rg.setColorAt(1.0, QColor(0, 0, 0, 0));
        p.fillRect(0, 0, w, h, rg);
    }

    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(QPen(QColor(148, 163, 184, 31), 1.5));
    p.setBrush(Qt::NoBrush);
    for (int i = 0; i < 6; ++i) {
        double r = (220.0 + i * 115.0) * (f / 1440.0);
        p.drawEllipse(QPointF(f * 0.82, b * 0.25), r, r);
    }
}

} // namespace

QList<WallpaperOption> WallpaperRenderer::presets() {
    return {
        {WallpaperId::Crimson,  "crimson",  "Crimson Obsidian", "Sculpted Satin Waves", "#dc2626"},
        {WallpaperId::Tahoe,    "tahoe",    "macOS Tahoe",      "Liquid Glass Waves",   "#0ea5e9"},
        {WallpaperId::Bamboo,   "bamboo",   "Bamboo Sanctuary", "Sunlit Kyoto Grove",   "#65a30d"},
        {WallpaperId::Sequoia,  "sequoia",  "Sequoia Dawn",     "Sierra Sunrise Peaks", "#f59e0b"},
        {WallpaperId::Sonoma,   "sonoma",   "Sonoma Horizon",   "California Valley Dusk","#8b5cf6"},
        {WallpaperId::Obsidian, "obsidian", "Obsidian Studio",  "Architectural Graphite","#6366f1"},
    };
}

void WallpaperRenderer::paintWallpaper(QPainter& p, int w, int h, WallpaperId id, const QString& customPath) const {
    if (id == WallpaperId::Custom && !customPath.isEmpty()) {
        QImage img(customPath);
        if (!img.isNull()) {
            double imgAspect = static_cast<double>(img.width()) / qMax(1, img.height());
            double scrAspect = static_cast<double>(w) / qMax(1, h);
            double drawW = w, drawH = h, dx = 0, dy = 0;
            if (imgAspect > scrAspect) {
                drawW = h * imgAspect;
                dx = (w - drawW) * 0.5;
            } else {
                drawH = w / imgAspect;
                dy = (h - drawH) * 0.5;
            }
            p.setRenderHint(QPainter::SmoothPixmapTransform, true);
            p.drawImage(QRectF(dx, dy, drawW, drawH), img);
            return;
        }
    }

    switch (id) {
        case WallpaperId::Tahoe: drawTahoe(p, w, h); break;
        case WallpaperId::Bamboo: drawBamboo(p, w, h); break;
        case WallpaperId::Sequoia: drawSequoia(p, w, h); break;
        case WallpaperId::Sonoma: drawSonoma(p, w, h); break;
        case WallpaperId::Obsidian: drawObsidian(p, w, h); break;
        case WallpaperId::Crimson:
        default: drawCrimson(p, w, h); break;
    }
}

const QImage& WallpaperRenderer::renderToScene(const QSize& size, WallpaperId id, const QString& customPath) {
    QSize target(qMax(16, size.width()), qMax(16, size.height()));
    if (!scene_.isNull() && cachedSize_ == target && cachedId_ == id && cachedCustom_ == customPath) {
        return scene_;
    }
    scene_ = QImage(target, QImage::Format_ARGB32_Premultiplied);
    scene_.fill(Qt::black);
    QPainter p(&scene_);
    paintWallpaper(p, target.width(), target.height(), id, customPath);
    p.end();
    cachedSize_ = target;
    cachedId_ = id;
    cachedCustom_ = customPath;
    return scene_;
}

QImage WallpaperRenderer::renderPreview(const QSize& size, WallpaperId id, const QString& customPath) const {
    QImage out(size, QImage::Format_ARGB32_Premultiplied);
    out.fill(Qt::black);
    QPainter p(&out);
    paintWallpaper(p, size.width(), size.height(), id, customPath);
    return out;
}

} // namespace chapri
