#include "GlassRenderer.h"

#include <QFont>
#include <QPainter>

#include <algorithm>
#include <cmath>

namespace chapri {

namespace {

inline double clamp01(double v) {
    return v < 0.0 ? 0.0 : (v > 1.0 ? 1.0 : v);
}

inline double smoothstep(double edge0, double edge1, double x) {
    double t = clamp01((x - edge0) / (edge1 - edge0));
    return t * t * (3.0 - 2.0 * t);
}

inline double sdRoundedBox(double px, double py, double bx, double by, double r) {
    double qx = std::abs(px) - (bx - r);
    double qy = std::abs(py) - (by - r);
    double mx = qx > 0.0 ? qx : 0.0;
    double my = qy > 0.0 ? qy : 0.0;
    double inside = qx > qy ? qx : qy;
    if (inside > 0.0) inside = 0.0;
    return std::sqrt(mx * mx + my * my) + inside - r;
}

inline void sampleBilinear(const QImage& img, double x, double y, double& outR, double& outG, double& outB) {
    const int w = img.width();
    const int h = img.height();
    if (w <= 0 || h <= 0) {
        outR = outG = outB = 0.0;
        return;
    }
    double cx = std::clamp(x, 0.0, static_cast<double>(w - 1));
    double cy = std::clamp(y, 0.0, static_cast<double>(h - 1));
    int x0 = static_cast<int>(cx);
    int y0 = static_cast<int>(cy);
    int x1 = x0 + 1 < w ? x0 + 1 : x0;
    int y1 = y0 + 1 < h ? y0 + 1 : y0;
    double fx = cx - x0;
    double fy = cy - y0;

    const QRgb* row0 = reinterpret_cast<const QRgb*>(img.constScanLine(y0));
    const QRgb* row1 = reinterpret_cast<const QRgb*>(img.constScanLine(y1));
    const QRgb c00 = row0[x0];
    const QRgb c10 = row0[x1];
    const QRgb c01 = row1[x0];
    const QRgb c11 = row1[x1];

    double w00 = (1.0 - fx) * (1.0 - fy);
    double w10 = fx * (1.0 - fy);
    double w01 = (1.0 - fx) * fy;
    double w11 = fx * fy;

    constexpr double inv = 1.0 / 255.0;
    outR = (qRed(c00) * w00 + qRed(c10) * w10 + qRed(c01) * w01 + qRed(c11) * w11) * inv;
    outG = (qGreen(c00) * w00 + qGreen(c10) * w10 + qGreen(c01) * w01 + qGreen(c11) * w11) * inv;
    outB = (qBlue(c00) * w00 + qBlue(c10) * w10 + qBlue(c01) * w01 + qBlue(c11) * w11) * inv;
}

inline void sampleBlurred(const QImage& img, double x, double y, double blurPx, double& outR, double& outG, double& outB) {
    if (blurPx <= 0.15) {
        sampleBilinear(img, x, y, outR, outG, outB);
        return;
    }
    if (blurPx <= 4.5) {
        static constexpr double taps[9][2] = {
            {0.0, 0.0}, {0.5, 0.0}, {-0.5, 0.0}, {0.0, 0.5}, {0.0, -0.5},
            {0.7, 0.7}, {-0.7, 0.7}, {0.7, -0.7}, {-0.7, -0.7}
        };
        static constexpr double weights[9] = {
            0.22, 0.11, 0.11, 0.11, 0.11, 0.085, 0.085, 0.085, 0.085
        };
        double sr = 0.0, sg = 0.0, sb = 0.0;
        for (int i = 0; i < 9; ++i) {
            double r, g, b;
            sampleBilinear(img, x + taps[i][0] * blurPx, y + taps[i][1] * blurPx, r, g, b);
            sr += r * weights[i];
            sg += g * weights[i];
            sb += b * weights[i];
        }
        outR = sr;
        outG = sg;
        outB = sb;
        return;
    }
    // Dual-ring 13-tap Gaussian/frost diffusion for higher blur radii
    static constexpr double taps13[13][2] = {
        {0.0, 0.0},
        {0.42, 0.0}, {-0.42, 0.0}, {0.0, 0.42}, {0.0, -0.42},
        {0.68, 0.68}, {-0.68, 0.68}, {0.68, -0.68}, {-0.68, -0.68},
        {1.05, 0.25}, {-1.05, -0.25}, {0.25, -1.05}, {-0.25, 1.05}
    };
    static constexpr double weights13[13] = {
        0.14, 0.09, 0.09, 0.09, 0.09,
        0.07, 0.07, 0.07, 0.07,
        0.055, 0.055, 0.055, 0.055
    };
    double sr = 0.0, sg = 0.0, sb = 0.0;
    for (int i = 0; i < 13; ++i) {
        double r, g, b;
        sampleBilinear(img, x + taps13[i][0] * blurPx, y + taps13[i][1] * blurPx, r, g, b);
        sr += r * weights13[i];
        sg += g * weights13[i];
        sb += b * weights13[i];
    }
    outR = sr;
    outG = sg;
    outB = sb;
}

} // namespace

QImage GlassRenderer::renderGlassPanel(
    const QImage& scene,
    const QRect& panelRect,
    double radius,
    const GlassParams& params,
    bool darkMode
) {
    const int w = panelRect.width();
    const int h = panelRect.height();
    if (w <= 2 || h <= 2 || scene.isNull()) {
        return {};
    }

    QImage out(w, h, QImage::Format_ARGB32_Premultiplied);
    out.fill(Qt::transparent);

    const double halfW = w * 0.5;
    const double halfH = h * 0.5;
    const double r = std::min(radius, std::min(halfW, halfH));
    const double bezel = std::min(params.bezelWidth, std::min(halfW, halfH) * 0.92);
    const double invBezel = 1.0 / std::max(bezel, 1.0);

    // Precompute normalized light directions matching shader JE
    const double l1x = -0.55, l1y = -0.68, l1z = 0.48;
    const double l1len = std::sqrt(l1x * l1x + l1y * l1y + l1z * l1z);
    const double nl1x = l1x / l1len, nl1y = l1y / l1len, nl1z = l1z / l1len;

    const double l2x = 0.58, l2y = 0.65, l2z = 0.48;
    const double l2len = std::sqrt(l2x * l2x + l2y * l2y + l2z * l2z);
    const double nl2x = l2x / l2len, nl2y = l2y / l2len, nl2z = l2z / l2len;

    // Half vectors with viewDir = (0, 0, 1)
    double h1x = nl1x, h1y = nl1y, h1z = nl1z + 1.0;
    const double h1len = std::sqrt(h1x * h1x + h1y * h1y + h1z * h1z);
    h1x /= h1len; h1y /= h1len; h1z /= h1len;

    double h2x = nl2x, h2y = nl2y, h2z = nl2z + 1.0;
    const double h2len = std::sqrt(h2x * h2x + h2y * h2y + h2z * h2z);
    h2x /= h2len; h2y /= h2len; h2z /= h2len;

    const double tintR = darkMode ? 0.09 : 0.98;
    const double tintG = darkMode ? 0.11 : 0.99;
    const double tintB = darkMode ? 0.16 : 1.00;

    const double d1len = std::sqrt(0.65 * 0.65 + 0.75 * 0.75);
    const double d1x = -0.65 / d1len, d1y = -0.75 / d1len;
    const double d2x = 0.65 / d1len, d2y = 0.75 / d1len;

    const int ox = panelRect.x();
    const int oy = panelRect.y();

    for (int y = 0; y < h; ++y) {
        QRgb* dst = reinterpret_cast<QRgb*>(out.scanLine(y));
        const double py = (y + 0.5) - halfH;
        const double screenY = oy + y + 0.5;

        for (int x = 0; x < w; ++x) {
            const double px = (x + 0.5) - halfW;
            const double sdf = sdRoundedBox(px, py, halfW, halfH, r);
            if (sdf > 1.2) {
                dst[x] = 0;
                continue;
            }

            const double edgeAlpha = 1.0 - smoothstep(-0.8, 0.9, sdf);
            const double distIn = sdf < 0.0 ? -sdf : 0.0;
            const double t = clamp01(distIn * invBezel);

            double rr = 0.0, gg = 0.0, bb = 0.0;
            const double screenX = ox + x + 0.5;

            if (t >= 0.999) {
                // Interior flat glass fast path (zero SDF gradient)
                const double magX = -px * (0.045 * params.refraction);
                const double magY = -py * (0.045 * params.refraction);
                const double disp = params.dispersion * 0.08;
                double dummy1, dummy2;
                sampleBlurred(scene, screenX + magX * (1.0 + disp), screenY + magY * (1.0 + disp), params.blurRadius, rr, dummy1, dummy2);
                sampleBlurred(scene, screenX + magX, screenY + magY, params.blurRadius, dummy1, gg, dummy2);
                sampleBlurred(scene, screenX + magX * (1.0 - disp), screenY + magY * (1.0 - disp), params.blurRadius, dummy1, dummy2, bb);

                const double lum = rr * 0.299 + gg * 0.587 + bb * 0.114;
                rr = lum + (rr - lum) * 1.14;
                gg = lum + (gg - lum) * 1.14;
                bb = lum + (bb - lum) * 1.14;

                rr = rr + (tintR - rr) * params.tintAlpha;
                gg = gg + (tintG - gg) * params.tintAlpha;
                bb = bb + (tintB - bb) * params.tintAlpha;
            } else {
                const double eps = 1.25;
                double gx = sdRoundedBox(px + eps, py, halfW, halfH, r) - sdRoundedBox(px - eps, py, halfW, halfH, r);
                double gy = sdRoundedBox(px, py + eps, halfW, halfH, r) - sdRoundedBox(px, py - eps, halfW, halfH, r);
                double glen = std::sqrt(gx * gx + gy * gy);
                if (glen > 0.0001) {
                    gx /= glen;
                    gy /= glen;
                } else {
                    gx = gy = 0.0;
                }

                const double meniscus = std::pow(1.0 - t, 1.85);
                const double magScale = -(0.045 * params.refraction) * (1.0 - meniscus * 0.5);
                const double rxVec = -gx * meniscus * params.refraction * bezel * 0.95 + px * magScale;
                const double ryVec = -gy * meniscus * params.refraction * bezel * 0.95 + py * magScale;

                const double dispSpread = params.dispersion * 0.32 * (0.25 + meniscus * 1.45);
                const double localBlur = params.blurRadius * (0.28 + 0.72 * smoothstep(0.0, 0.7, t));

                double d1, d2;
                sampleBlurred(scene, screenX + rxVec * (1.0 + dispSpread), screenY + ryVec * (1.0 + dispSpread), localBlur, rr, d1, d2);
                sampleBlurred(scene, screenX + rxVec, screenY + ryVec, localBlur, d1, gg, d2);
                sampleBlurred(scene, screenX + rxVec * (1.0 - dispSpread), screenY + ryVec * (1.0 - dispSpread), localBlur, d1, d2, bb);

                const double lum = rr * 0.299 + gg * 0.587 + bb * 0.114;
                rr = lum + (rr - lum) * 1.14;
                gg = lum + (gg - lum) * 1.14;
                bb = lum + (bb - lum) * 1.14;

                const double nz = std::sqrt(std::max(0.06, 1.0 - meniscus * meniscus * 0.85));
                double n3x = gx * meniscus * 1.35;
                double n3y = gy * meniscus * 1.35;
                double n3z = nz;
                const double n3len = std::sqrt(n3x * n3x + n3y * n3y + n3z * n3z);
                n3x /= n3len; n3y /= n3len; n3z /= n3len;

                const double fresnelTerm = std::pow(1.0 - std::max(0.0, n3z), 2.1) * params.fresnel;
                const double spec1 = std::pow(std::max(0.0, n3x * h1x + n3y * h1y + n3z * h1z), 22.0) * meniscus * params.specular;
                const double spec2 = std::pow(std::max(0.0, n3x * h2x + n3y * h2y + n3z * h2z), 26.0) * meniscus * params.specular * 0.75;

                const double rimMask = smoothstep(2.2, 0.0, distIn) * (1.0 - smoothstep(-0.8, 0.2, sdf));
                const double dirRim = 0.52 +
                    0.48 * std::max(0.0, gx * d1x + gy * d1y) +
                    0.32 * std::max(0.0, gx * d2x + gy * d2y);

                rr = rr + (tintR - rr) * params.tintAlpha;
                gg = gg + (tintG - gg) * params.tintAlpha;
                bb = bb + (tintB - bb) * params.tintAlpha;

                const double sAdd = spec1 * 0.72 + spec2 * 0.48;
                rr += sAdd * 1.0 + fresnelTerm * 0.26 * 0.88 + rimMask * dirRim * (0.28 + 0.22 * params.specular);
                gg += sAdd * 0.99 + fresnelTerm * 0.26 * 0.95 + rimMask * dirRim * (0.28 + 0.22 * params.specular);
                bb += sAdd * 0.96 + fresnelTerm * 0.26 * 1.00 + rimMask * dirRim * (0.28 + 0.22 * params.specular);

                const double innerShade = smoothstep(0.0, 4.0, distIn) * (1.0 - smoothstep(4.0, 14.0, distIn));
                const double shade = 1.0 - innerShade * 0.05;
                rr *= shade;
                gg *= shade;
                bb *= shade;
            }

            const int a = static_cast<int>(clamp01(edgeAlpha) * 255.0 + 0.5);
            const int ir = static_cast<int>(clamp01(rr) * a + 0.5);
            const int ig = static_cast<int>(clamp01(gg) * a + 0.5);
            const int ib = static_cast<int>(clamp01(bb) * a + 0.5);
            dst[x] = qRgba(ir, ig, ib, a);
        }
    }
    return out;
}

QImage GlassRenderer::renderMaskedClock(
    const QImage& scene,
    const QRect& clockRect,
    const QString& timeText,
    const GlassParams& params
) {
    const int w = clockRect.width();
    const int h = clockRect.height();
    if (w <= 4 || h <= 4 || scene.isNull()) return {};

    // Render smooth text mask (2-pass slight softening so gradient bevel is clean)
    QImage mask(w, h, QImage::Format_ARGB32);
    mask.fill(Qt::transparent);
    {
        QPainter mp(&mask);
        mp.setRenderHint(QPainter::Antialiasing, true);
        mp.setRenderHint(QPainter::TextAntialiasing, true);
        QFont font("Inter", 62, QFont::Bold);
        font.setStyleHint(QFont::SansSerif);
        font.setPixelSize(82);
        mp.setFont(font);
        mp.setPen(QColor(255, 255, 255, 255));
        mp.drawText(QRect(0, 0, w, h), Qt::AlignCenter, timeText);
    }

    // Soften alpha mask slightly (radius 1.4px equivalent) for smooth beveled normals
    QImage softMask(w, h, QImage::Format_Grayscale8);
    softMask.fill(0);
    for (int y = 1; y < h - 1; ++y) {
        const QRgb* rPrev = reinterpret_cast<const QRgb*>(mask.constScanLine(y - 1));
        const QRgb* rCurr = reinterpret_cast<const QRgb*>(mask.constScanLine(y));
        const QRgb* rNext = reinterpret_cast<const QRgb*>(mask.constScanLine(y + 1));
        uchar* dst = softMask.scanLine(y);
        for (int x = 1; x < w - 1; ++x) {
            int sum = qAlpha(rCurr[x]) * 4 +
                      (qAlpha(rCurr[x - 1]) + qAlpha(rCurr[x + 1]) + qAlpha(rPrev[x]) + qAlpha(rNext[x])) * 2 +
                      (qAlpha(rPrev[x - 1]) + qAlpha(rPrev[x + 1]) + qAlpha(rNext[x - 1]) + qAlpha(rNext[x + 1]));
            dst[x] = static_cast<uchar>(sum / 16);
        }
    }

    QImage out(w, h, QImage::Format_ARGB32_Premultiplied);
    out.fill(Qt::transparent);

    const double l1len = std::sqrt(0.6 * 0.6 + 0.7 * 0.7 + 0.45 * 0.45);
    double h1x = -0.6 / l1len, h1y = -0.7 / l1len, h1z = 0.45 / l1len + 1.0;
    double h1l = std::sqrt(h1x * h1x + h1y * h1y + h1z * h1z);
    h1x /= h1l; h1y /= h1l; h1z /= h1l;

    double h2x = 0.6 / l1len, h2y = 0.65 / l1len, h2z = 0.45 / l1len + 1.0;
    double h2l = std::sqrt(h2x * h2x + h2y * h2y + h2z * h2z);
    h2x /= h2l; h2y /= h2l; h2z /= h2l;

    const int ox = clockRect.x();
    const int oy = clockRect.y();

    auto sampleA = [&](int x, int y) -> double {
        x = std::clamp(x, 0, w - 1);
        y = std::clamp(y, 0, h - 1);
        return softMask.constScanLine(y)[x] / 255.0;
    };

    for (int y = 0; y < h; ++y) {
        QRgb* dst = reinterpret_cast<QRgb*>(out.scanLine(y));
        const double screenY = oy + y + 0.5;
        for (int x = 0; x < w; ++x) {
            double alpha = sampleA(x, y);
            if (alpha < 0.04) {
                dst[x] = 0;
                continue;
            }
            double dx = sampleA(x + 2, y) - sampleA(x - 2, y);
            double dy = sampleA(x, y + 2) - sampleA(x, y - 2);
            double glen = std::sqrt(dx * dx + dy * dy);
            double edgeStrength = clamp01(glen * 2.2);
            double nx = glen > 0.001 ? dx / glen : 0.0;
            double ny = glen > 0.001 ? dy / glen : 0.0;

            double rxVec = -nx * edgeStrength * 16.0 * params.refraction;
            double ryVec = -ny * edgeStrength * 16.0 * params.refraction;
            double disp = params.dispersion * 0.35;

            const double sx = ox + x + 0.5;
            double r, g, b, d1, d2;
            sampleBilinear(scene, sx + rxVec * (1.0 + disp), screenY + ryVec * (1.0 + disp), r, d1, d2);
            sampleBilinear(scene, sx + rxVec, screenY + ryVec, d1, g, d2);
            sampleBilinear(scene, sx + rxVec * (1.0 - disp), screenY + ryVec * (1.0 - disp), d1, d2, b);

            double coreR = r * 0.65 * 0.72 + 0.18 * 0.28;
            double coreG = g * 0.65 * 0.72 + 0.19 * 0.28;
            double coreB = b * 0.65 * 0.72 + 0.22 * 0.28;

            double n3z = std::sqrt(std::max(0.05, 1.0 - edgeStrength * edgeStrength * 0.85));
            double n3x = nx * edgeStrength * 1.4;
            double n3y = ny * edgeStrength * 1.4;
            double n3l = std::sqrt(n3x * n3x + n3y * n3y + n3z * n3z);
            n3x /= n3l; n3y /= n3l; n3z /= n3l;

            double spec1 = std::pow(std::max(0.0, n3x * h1x + n3y * h1y + n3z * h1z), 14.0);
            double spec2 = std::pow(std::max(0.0, n3x * h2x + n3y * h2y + n3z * h2z), 18.0);
            double rim = smoothstep(0.12, 0.65, alpha) * (1.0 - smoothstep(0.7, 0.99, alpha));
            double add = (spec1 * 0.8 + spec2 * 0.55) * params.specular + rim * 0.36;

            double outA = smoothstep(0.04, 0.35, alpha) * 0.92;
            int ia = static_cast<int>(clamp01(outA) * 255.0 + 0.5);
            int ir = static_cast<int>(clamp01(coreR + add) * ia + 0.5);
            int ig = static_cast<int>(clamp01(coreG + add) * ia + 0.5);
            int ib = static_cast<int>(clamp01(coreB + add) * ia + 0.5);
            dst[x] = qRgba(ir, ig, ib, ia);
        }
    }
    return out;
}

QImage GlassRenderer::renderStencilClock(
    const QImage& scene,
    const QRect& clockRect,
    const QString& timeText
) {
    const int w = clockRect.width();
    const int h = clockRect.height();
    if (w <= 4 || h <= 4 || scene.isNull()) return {};

    // Build extra-bold frosted stencil mask with crisp vertical stencil cuts through character columns
    QImage mask(w, h, QImage::Format_ARGB32);
    mask.fill(Qt::transparent);
    {
        QPainter mp(&mask);
        mp.setRenderHint(QPainter::Antialiasing, true);
        mp.setRenderHint(QPainter::TextAntialiasing, true);
        QFont font("Inter", 68, QFont::Black);
        font.setStyleHint(QFont::SansSerif);
        font.setPixelSize(92);
        mp.setFont(font);
        mp.setPen(QColor(255, 255, 255, 255));
        mp.drawText(QRect(0, 0, w, h), Qt::AlignCenter, timeText);

        // Apply clean stencil hairline cuts matching the Tahoe Lock Screen photo
        mp.setCompositionMode(QPainter::CompositionMode_Clear);
        QFontMetrics fm(font);
        const int totalW = fm.horizontalAdvance(timeText);
        int curX = (w - totalW) / 2;
        for (int i = 0; i < timeText.size(); ++i) {
            const QChar ch = timeText.at(i);
            const int cw = fm.horizontalAdvance(ch);
            if (ch.isDigit()) {
                const int cx = curX + cw / 2;
                mp.fillRect(cx - 2, 12, 3, h - 24, Qt::transparent);
            }
            curX += cw;
        }
    }

    QImage out(w, h, QImage::Format_ARGB32_Premultiplied);
    out.fill(Qt::transparent);

    const int ox = clockRect.x();
    const int oy = clockRect.y();
    for (int y = 0; y < h; ++y) {
        const QRgb* mRow = reinterpret_cast<const QRgb*>(mask.constScanLine(y));
        QRgb* dst = reinterpret_cast<QRgb*>(out.scanLine(y));
        const double sy = oy + y + 0.5;
        const double vertFade = 0.72 + 0.24 * (1.0 - static_cast<double>(y) / qMax(1, h));
        for (int x = 0; x < w; ++x) {
            const int ma = qAlpha(mRow[x]);
            if (ma < 6) {
                dst[x] = 0;
                continue;
            }
            double r, g, b;
            sampleBlurred(scene, ox + x + 0.5, sy, 6.5, r, g, b);
            // Frosted translucent white blended with blurred wallpaper behind the digits
            const double alpha = (ma / 255.0) * 0.88;
            const double fr = clamp01(r * 0.34 + 0.66 * vertFade);
            const double fg = clamp01(g * 0.34 + 0.68 * vertFade);
            const double fb = clamp01(b * 0.34 + 0.72 * vertFade);
            const int ia = static_cast<int>(alpha * 255.0 + 0.5);
            dst[x] = qRgba(
                static_cast<int>(fr * ia + 0.5),
                static_cast<int>(fg * ia + 0.5),
                static_cast<int>(fb * ia + 0.5),
                ia
            );
        }
    }
    return out;
}

} // namespace chapri
