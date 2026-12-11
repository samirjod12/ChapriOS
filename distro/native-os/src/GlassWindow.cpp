#include "GlassWindow.h"
#include "GlassRenderer.h"

#include <QEnterEvent>
#include <QHBoxLayout>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QVBoxLayout>

namespace chapri {

GlassWindow::GlassWindow(
    const QString& instanceId,
    const QString& appKey,
    const QString& title,
    int minW,
    int minH,
    const DesktopCustomization* prefs,
    std::function<const QImage&()> sceneProvider,
    QWidget* parent
)
    : QWidget(parent)
    , instanceId_(instanceId)
    , appKey_(appKey)
    , title_(title)
    , minW_(minW)
    , minH_(minH)
    , prefs_(prefs)
    , sceneProvider_(std::move(sceneProvider)) {
    setMouseTracking(true);
    setMinimumSize(minW_, minH_);
    setAttribute(Qt::WA_StyledBackground, false);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(1, 1, 1, 1);
    root->setSpacing(0);

    titleBar_ = new QWidget(this);
    titleBar_->setFixedHeight(38);
    titleBar_->setMouseTracking(true);
    titleBar_->installEventFilter(this);

    auto* tbLayout = new QHBoxLayout(titleBar_);
    tbLayout->setContentsMargins(14, 0, 14, 0);
    tbLayout->setSpacing(8);

    btnContainer_ = new QWidget(titleBar_);
    btnContainer_->setMouseTracking(true);
    auto* btnLay = new QHBoxLayout(btnContainer_);
    btnLay->setContentsMargins(0, 0, 0, 0);
    btnLay->setSpacing(8);

    closeBtn_ = new QPushButton(btnContainer_);
    minBtn_ = new QPushButton(btnContainer_);
    maxBtn_ = new QPushButton(btnContainer_);
    closeBtn_->setFixedSize(13, 13);
    minBtn_->setFixedSize(13, 13);
    maxBtn_->setFixedSize(13, 13);
    closeBtn_->setCursor(Qt::ArrowCursor);
    minBtn_->setCursor(Qt::ArrowCursor);
    maxBtn_->setCursor(Qt::ArrowCursor);
    closeBtn_->setToolTip("Close");
    minBtn_->setToolTip("Minimize");
    maxBtn_->setToolTip("Zoom");

    btnLay->addWidget(closeBtn_);
    btnLay->addWidget(minBtn_);
    btnLay->addWidget(maxBtn_);

    titleLabel_ = new QLabel(title_, titleBar_);
    titleLabel_->setAlignment(Qt::AlignCenter);
    titleLabel_->setAttribute(Qt::WA_TransparentForMouseEvents, true);

    auto* spacer = new QWidget(titleBar_);
    spacer->setFixedWidth(56);
    spacer->setAttribute(Qt::WA_TransparentForMouseEvents, true);

    if (prefs_ && prefs_->windowButtonSide == WindowButtonSide::Right) {
        tbLayout->addWidget(spacer);
        tbLayout->addWidget(titleLabel_, 1);
        tbLayout->addWidget(btnContainer_);
    } else {
        tbLayout->addWidget(btnContainer_);
        tbLayout->addWidget(titleLabel_, 1);
        tbLayout->addWidget(spacer);
    }

    contentHost_ = new QWidget(this);
    contentHost_->setMouseTracking(true);
    contentHost_->installEventFilter(this);
    auto* hostLay = new QVBoxLayout(contentHost_);
    hostLay->setContentsMargins(0, 0, 0, 0);
    hostLay->setSpacing(0);

    root->addWidget(titleBar_);
    root->addWidget(contentHost_, 1);

    connect(closeBtn_, &QPushButton::clicked, this, [this]() { emit closeRequested(this); });
    connect(minBtn_, &QPushButton::clicked, this, [this]() { emit minimizeRequested(this); });
    connect(maxBtn_, &QPushButton::clicked, this, [this]() { toggleMaximize(); });

    glassDebounceTimer_ = new QTimer(this);
    glassDebounceTimer_->setSingleShot(true);
    glassDebounceTimer_->setInterval(36);
    connect(glassDebounceTimer_, &QTimer::timeout, this, [this]() {
        rebuildGlassCache();
        update();
    });

    rebuildButtonStyle();
}

void GlassWindow::setContentWidget(QWidget* w) {
    if (!w) return;
    content_ = w;
    w->setParent(contentHost_);
    contentHost_->layout()->addWidget(w);
    w->installEventFilter(this);
}

void GlassWindow::setWindowTitleText(const QString& t) {
    title_ = t;
    if (titleLabel_) titleLabel_->setText(t);
}

void GlassWindow::setMinimizedToDock(bool m) {
    minimized_ = m;
    if (m) hide();
    else {
        show();
        raise();
        emit focusRequested(this);
    }
}

void GlassWindow::toggleMaximize() {
    if (maximized_) {
        maximized_ = false;
        snapped_ = false;
        if (normalGeom_.isValid()) setGeometry(normalGeom_);
    } else {
        if (!snapped_) {
            normalGeom_ = geometry();
        }
        maximized_ = true;
        snapped_ = false;
        if (safeArea_.isValid()) {
            setGeometry(safeArea_);
        } else if (parentWidget()) {
            setGeometry(parentWidget()->rect().adjusted(8, 34, -8, -82));
        }
    }
    refreshGlass();
}

void GlassWindow::setFocusedWindow(bool f) {
    if (focused_ == f) return;
    focused_ = f;
    rebuildButtonStyle();
    update();
}

void GlassWindow::updateDesktopBounds(const QRect& safeArea) {
    safeArea_ = safeArea;
    if (maximized_ && safeArea_.isValid()) {
        setGeometry(safeArea_);
        refreshGlass();
    }
}

void GlassWindow::refreshGlass() {
    if (titleBar_ && prefs_) {
        auto* tbLayout = qobject_cast<QHBoxLayout*>(titleBar_->layout());
        if (tbLayout) {
            while (tbLayout->count() > 0) tbLayout->takeAt(0);
            QWidget* spacer = nullptr;
            // Rebuild exact order without deleting widgets
            for (QObject* ch : titleBar_->children()) {
                if (auto* w = qobject_cast<QWidget*>(ch)) {
                    if (w != btnContainer_ && w != titleLabel_) {
                        spacer = w;
                        break;
                    }
                }
            }
            if (prefs_->windowButtonSide == WindowButtonSide::Right) {
                if (spacer) tbLayout->addWidget(spacer);
                tbLayout->addWidget(titleLabel_, 1);
                tbLayout->addWidget(btnContainer_);
            } else {
                tbLayout->addWidget(btnContainer_);
                tbLayout->addWidget(titleLabel_, 1);
                if (spacer) tbLayout->addWidget(spacer);
            }
        }
    }
    rebuildButtonStyle();
    lastGlassSig_.clear();
    rebuildGlassCache();
    update();
}

void GlassWindow::rebuildButtonStyle() {
    const bool dark = prefs_ ? prefs_->darkMode : true;
    const WindowButtonStyle style = prefs_ ? prefs_->windowButtonStyle : WindowButtonStyle::Traffic;

    if (titleLabel_) {
        titleLabel_->setStyleSheet(QString(
            "font-family: 'Inter', sans-serif; font-size: 12px; font-weight: 600; color: %1; background: transparent;"
        ).arg(dark ? (focused_ ? "rgba(255,255,255,0.92)" : "rgba(255,255,255,0.52)")
                   : (focused_ ? "rgba(24,24,27,0.92)" : "rgba(24,24,27,0.52)")));
    }

    auto makeBtnCss = [&](const QString& normalBg, const QString& hoverBg, const QString& symbol) {
        return QString(
            "QPushButton { background: %1; border-radius: 6px; border: 1px solid rgba(0,0,0,0.18); "
            "color: transparent; font-size: 9px; font-weight: 700; padding: 0; } "
            "QPushButton:hover { background: %2; color: rgba(0,0,0,0.72); }"
        ).arg(normalBg, hoverBg);
    };

    if (style == WindowButtonStyle::Traffic) {
        const QString dim = dark ? "rgba(255,255,255,0.18)" : "rgba(0,0,0,0.16)";
        closeBtn_->setText("×");
        minBtn_->setText("−");
        maxBtn_->setText("+");
        closeBtn_->setStyleSheet(makeBtnCss(focused_ ? "#FF5F57" : dim, "#FF5F57", "×"));
        minBtn_->setStyleSheet(makeBtnCss(focused_ ? "#FEBC2E" : dim, "#FEBC2E", "−"));
        maxBtn_->setStyleSheet(makeBtnCss(focused_ ? "#28C840" : dim, "#28C840", "+"));
    } else if (style == WindowButtonStyle::Glass) {
        const QString g = dark ? "rgba(255,255,255,0.20)" : "rgba(255,255,255,0.68)";
        closeBtn_->setText("×");
        minBtn_->setText("−");
        maxBtn_->setText("+");
        closeBtn_->setStyleSheet(makeBtnCss(g, "#FF5F57", "×"));
        minBtn_->setStyleSheet(makeBtnCss(g, "#FEBC2E", "−"));
        maxBtn_->setStyleSheet(makeBtnCss(g, "#28C840", "+"));
    } else {
        closeBtn_->setText("×");
        minBtn_->setText("−");
        maxBtn_->setText("□");
        const QString mBg = dark ? "rgba(255,255,255,0.10)" : "rgba(0,0,0,0.08)";
        const QString mFg = dark ? "#E4E4E7" : "#18181B";
        QString css = QString(
            "QPushButton { background: %1; border-radius: 6px; border: none; color: %2; font-size: 10px; font-weight: 600; } "
            "QPushButton:hover { background: rgba(59,130,246,0.75); color: white; }"
        ).arg(mBg, mFg);
        closeBtn_->setStyleSheet(css);
        minBtn_->setStyleSheet(css);
        maxBtn_->setStyleSheet(css);
    }
}

void GlassWindow::rebuildGlassCache() {
    if (!prefs_ || !sceneProvider_ || width() <= 4 || height() <= 4) return;
    const QImage& scene = sceneProvider_();
    if (scene.isNull()) return;

    const QString sig = QString("%1_%2_%3_%4_%5_%6_%7_%8_%9")
        .arg(geometry().x()).arg(geometry().y())
        .arg(width()).arg(height())
        .arg(prefs_->windowRadius)
        .arg(prefs_->gaussianBlur, 0, 'f', 1)
        .arg(prefs_->frostBlur, 0, 'f', 1)
        .arg(prefs_->windowOpacity)
        .arg(prefs_->darkMode ? 1 : 0);
    if (sig == lastGlassSig_ && !glassFrameCache_.isNull()) return;

    GlassParams wp = prefs_->resolvedPanelGlass(GlassType::Regular, prefs_->windowOpacity, prefs_->gaussianBlur);
    glassFrameCache_ = GlassRenderer::renderGlassPanel(scene, geometry(), prefs_->windowRadius, wp, prefs_->darkMode);
    lastGlassGeom_ = geometry();
    lastGlassSig_ = sig;
}

void GlassWindow::scheduleGlassRebuild() {
    if (glassDebounceTimer_) {
        glassDebounceTimer_->start();
    }
}

QRect GlassWindow::computeSnapRect(const QPoint& parentCursorPos) const {
    if (!safeArea_.isValid()) return {};
    if (parentCursorPos.y() <= safeArea_.top() + 6) {
        return safeArea_;
    }
    if (parentCursorPos.x() <= safeArea_.left() + 8) {
        return QRect(safeArea_.left(), safeArea_.top(), safeArea_.width() / 2 - 4, safeArea_.height());
    }
    if (parentCursorPos.x() >= safeArea_.right() - 8) {
        int half = safeArea_.width() / 2;
        return QRect(safeArea_.left() + half + 4, safeArea_.top(), safeArea_.width() - half - 4, safeArea_.height());
    }
    return {};
}

int GlassWindow::detectEdge(const QPoint& pos) const {
    if (maximized_) return EdgeNone;
    constexpr int m = 7;
    int edge = EdgeNone;
    if (pos.x() <= m) edge |= EdgeLeft;
    else if (pos.x() >= width() - m) edge |= EdgeRight;
    if (pos.y() <= m) edge |= EdgeTop;
    else if (pos.y() >= height() - m) edge |= EdgeBottom;
    return edge;
}

void GlassWindow::updateCursorForPos(const QPoint& pos) {
    const int e = detectEdge(pos);
    if ((e == (EdgeLeft | EdgeTop)) || (e == (EdgeRight | EdgeBottom))) {
        setCursor(Qt::SizeFDiagCursor);
    } else if ((e == (EdgeRight | EdgeTop)) || (e == (EdgeLeft | EdgeBottom))) {
        setCursor(Qt::SizeBDiagCursor);
    } else if ((e & EdgeLeft) || (e & EdgeRight)) {
        setCursor(Qt::SizeHorCursor);
    } else if ((e & EdgeTop) || (e & EdgeBottom)) {
        setCursor(Qt::SizeVerCursor);
    } else {
        setCursor(Qt::ArrowCursor);
    }
}

bool GlassWindow::eventFilter(QObject* watched, QEvent* event) {
    if (event->type() == QEvent::MouseButtonPress) {
        raise();
        emit focusRequested(this);
    }
    if (watched == titleBar_) {
        if (event->type() == QEvent::MouseButtonPress) {
            auto* me = static_cast<QMouseEvent*>(event);
            if (me->button() == Qt::LeftButton) {
                QPoint winPos = me->position().toPoint() + titleBar_->pos();
                int edge = detectEdge(winPos);
                if (edge != EdgeNone) {
                    resizeEdges_ = edge;
                    resizeStartGlobal_ = me->globalPosition().toPoint();
                    resizeStartGeom_ = geometry();
                    return true;
                }
                if (maximized_ || snapped_) {
                    // Restore normal width seamlessly while dragging (Windows-style restore on drag)
                    QRect restored = normalGeom_.isValid() ? normalGeom_ : QRect(x(), y(), qMax(minW_, 720), qMax(minH_, 480));
                    double ratio = static_cast<double>(me->position().toPoint().x()) / qMax(1, width());
                    maximized_ = false;
                    snapped_ = false;
                    int newX = mapToParent(me->position().toPoint()).x() - static_cast<int>(restored.width() * ratio);
                    int newY = qMax(safeArea_.isValid() ? safeArea_.top() : 28, y());
                    setGeometry(newX, newY, restored.width(), restored.height());
                }
                dragging_ = true;
                dragOffset_ = me->globalPosition().toPoint() - pos();
                pendingSnapRect_ = QRect();
                return true;
            }
        } else if (event->type() == QEvent::MouseMove) {
            auto* me = static_cast<QMouseEvent*>(event);
            if (dragging_) {
                QPoint np = me->globalPosition().toPoint() - dragOffset_;
                int minTop = safeArea_.isValid() ? safeArea_.top() : 28;
                int maxTop = qMax(minTop, safeArea_.isValid() ? safeArea_.bottom() - 36 : 900);
                np.setY(qBound(minTop, np.y(), maxTop));
                move(np);
                if (parentWidget()) {
                    QPoint parentPt = parentWidget()->mapFromGlobal(me->globalPosition().toPoint());
                    QRect snap = computeSnapRect(parentPt);
                    if (snap != pendingSnapRect_) {
                        pendingSnapRect_ = snap;
                        emit snapPreviewChanged(pendingSnapRect_, pendingSnapRect_.isValid());
                    }
                }
                update();
                return true;
            }
            if (resizeEdges_ != EdgeNone) {
                QPoint delta = me->globalPosition().toPoint() - resizeStartGlobal_;
                QRect g = resizeStartGeom_;
                if (resizeEdges_ & EdgeLeft) {
                    int newX = qMin(g.right() - minW_ + 1, g.left() + delta.x());
                    g.setLeft(newX);
                }
                if (resizeEdges_ & EdgeRight) {
                    int newW = qMax(minW_, resizeStartGeom_.width() + delta.x());
                    g.setWidth(newW);
                }
                if (resizeEdges_ & EdgeTop) {
                    int minTop = safeArea_.isValid() ? safeArea_.top() : 28;
                    int maxY = qMax(minTop, g.bottom() - minH_ + 1);
                    int newY = qBound(minTop, g.top() + delta.y(), maxY);
                    g.setTop(newY);
                }
                if (resizeEdges_ & EdgeBottom) {
                    int newH = qMax(minH_, resizeStartGeom_.height() + delta.y());
                    g.setHeight(newH);
                }
                setGeometry(g);
                update();
                return true;
            }
            updateCursorForPos(me->position().toPoint() + titleBar_->pos());
        } else if (event->type() == QEvent::MouseButtonRelease) {
            bool wasDragging = dragging_;
            bool wasResizing = (resizeEdges_ != EdgeNone);
            dragging_ = false;
            resizeEdges_ = EdgeNone;
            if (wasDragging && pendingSnapRect_.isValid()) {
                normalGeom_ = geometry();
                snapped_ = true;
                maximized_ = (pendingSnapRect_ == safeArea_);
                setGeometry(pendingSnapRect_);
                pendingSnapRect_ = QRect();
                emit snapPreviewChanged(QRect(), false);
            } else if (wasDragging) {
                emit snapPreviewChanged(QRect(), false);
            }
            if (wasDragging || wasResizing) {
                scheduleGlassRebuild();
                update();
            }
        } else if (event->type() == QEvent::MouseButtonDblClick) {
            toggleMaximize();
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void GlassWindow::paintEvent(QPaintEvent* /*event*/) {
    const bool interacting = dragging_ || (resizeEdges_ != EdgeNone);
    if (!interacting && glassFrameCache_.isNull()) {
        rebuildGlassCache();
    }

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const double rad = prefs_ ? prefs_->windowRadius : 16.0;
    const bool dark = prefs_ ? prefs_->darkMode : true;

    QPainterPath clipPath;
    clipPath.addRoundedRect(rect().adjusted(0, 0, -1, -1), rad, rad);
    p.setClipPath(clipPath);

    if (interacting && sceneProvider_) {
        const QImage& scene = sceneProvider_();
        if (!scene.isNull()) {
            // Fast 60fps direct wallpaper blit during active drag/resize (zero CPU shader stall)
            p.drawImage(rect(), scene, geometry().intersected(scene.rect()));
        } else {
            p.fillPath(clipPath, dark ? QColor(18, 20, 26, 225) : QColor(250, 250, 252, 230));
        }
    } else if (!glassFrameCache_.isNull() && glassFrameCache_.size() == size()) {
        p.drawImage(rect(), glassFrameCache_);
    } else if (!glassFrameCache_.isNull()) {
        p.drawImage(rect(), glassFrameCache_);
    } else {
        p.fillPath(clipPath, dark ? QColor(18, 20, 26, 225) : QColor(250, 250, 252, 230));
    }

    // Translucent body tint over the refracted glass so text/UI inside apps is crisp
    const int op = prefs_ ? prefs_->windowOpacity : 54;
    const int titleAlpha = dark ? qBound(60, op * 2, 210) : qBound(90, op * 2 + 20, 235);
    p.fillRect(0, 0, width(), 38, dark ? QColor(20, 22, 28, titleAlpha) : QColor(255, 255, 255, titleAlpha));
    p.setPen(dark ? QColor(255, 255, 255, 22) : QColor(0, 0, 0, 20));
    p.drawLine(0, 38, width(), 38);

    // Content area crisp glass backing
    const int bodyAlpha = dark ? qBound(150, 145 + op, 240) : qBound(175, 165 + op, 245);
    p.fillRect(0, 39, width(), height() - 39,
               dark ? QColor(14, 15, 20, bodyAlpha) : QColor(250, 251, 253, bodyAlpha));

    p.setClipping(false);
    QColor borderCol = focused_
        ? (dark ? QColor(255, 255, 255, 58) : QColor(255, 255, 255, 180))
        : (dark ? QColor(255, 255, 255, 26) : QColor(0, 0, 0, 32));
    p.setPen(QPen(borderCol, 1.2));
    p.drawRoundedRect(QRectF(0.6, 0.6, width() - 1.2, height() - 1.2), rad, rad);
}

void GlassWindow::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    if (resizeEdges_ == EdgeNone) {
        scheduleGlassRebuild();
    }
}

void GlassWindow::mousePressEvent(QMouseEvent* event) {
    raise();
    emit focusRequested(this);
    if (event->button() == Qt::LeftButton) {
        int edge = detectEdge(event->position().toPoint());
        if (edge != EdgeNone) {
            resizeEdges_ = edge;
            resizeStartGlobal_ = event->globalPosition().toPoint();
            resizeStartGeom_ = geometry();
            event->accept();
            return;
        }
    }
    QWidget::mousePressEvent(event);
}

void GlassWindow::mouseMoveEvent(QMouseEvent* event) {
    if (resizeEdges_ != EdgeNone) {
        QPoint delta = event->globalPosition().toPoint() - resizeStartGlobal_;
        QRect g = resizeStartGeom_;
        if (resizeEdges_ & EdgeLeft) {
            g.setLeft(qMin(g.right() - minW_ + 1, g.left() + delta.x()));
        }
        if (resizeEdges_ & EdgeRight) {
            g.setWidth(qMax(minW_, resizeStartGeom_.width() + delta.x()));
        }
        if (resizeEdges_ & EdgeTop) {
            int minTop = safeArea_.isValid() ? safeArea_.top() : 28;
            int maxY = qMax(minTop, g.bottom() - minH_ + 1);
            g.setTop(qBound(minTop, g.top() + delta.y(), maxY));
        }
        if (resizeEdges_ & EdgeBottom) {
            g.setHeight(qMax(minH_, resizeStartGeom_.height() + delta.y()));
        }
        setGeometry(g);
        update();
        event->accept();
        return;
    }
    updateCursorForPos(event->position().toPoint());
    QWidget::mouseMoveEvent(event);
}

void GlassWindow::mouseReleaseEvent(QMouseEvent* event) {
    const bool wasResizing = (resizeEdges_ != EdgeNone);
    dragging_ = false;
    resizeEdges_ = EdgeNone;
    emit snapPreviewChanged(QRect(), false);
    if (wasResizing) {
        scheduleGlassRebuild();
    }
    QWidget::mouseReleaseEvent(event);
}

void GlassWindow::mouseDoubleClickEvent(QMouseEvent* event) {
    if (event->position().toPoint().y() <= 38) {
        toggleMaximize();
        event->accept();
        return;
    }
    QWidget::mouseDoubleClickEvent(event);
}

} // namespace chapri
