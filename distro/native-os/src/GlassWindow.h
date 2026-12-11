#pragma once

#include "DesktopState.h"

#include <QImage>
#include <QLabel>
#include <QPushButton>
#include <QRect>
#include <QTimer>
#include <QWidget>

#include <functional>

namespace chapri {

class GlassWindow : public QWidget {
    Q_OBJECT
public:
    explicit GlassWindow(
        const QString& instanceId,
        const QString& appKey,
        const QString& title,
        int minW,
        int minH,
        const DesktopCustomization* prefs,
        std::function<const QImage&()> sceneProvider,
        QWidget* parent = nullptr
    );

    void setContentWidget(QWidget* w);
    QWidget* contentWidget() const { return content_; }

    QString instanceId() const { return instanceId_; }
    QString appKey() const { return appKey_; }
    QString title() const { return title_; }
    void setWindowTitleText(const QString& t);

    bool isMinimizedToDock() const { return minimized_; }
    void setMinimizedToDock(bool m);

    bool isMaximizedBounds() const { return maximized_; }
    void toggleMaximize();

    bool isFocusedWindow() const { return focused_; }
    void setFocusedWindow(bool f);

    void refreshGlass();
    void updateDesktopBounds(const QRect& safeArea);

signals:
    void focusRequested(chapri::GlassWindow* win);
    void minimizeRequested(chapri::GlassWindow* win);
    void closeRequested(chapri::GlassWindow* win);
    void snapPreviewChanged(const QRect& previewRect, bool visible);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;

private:
    enum ResizeEdge {
        EdgeNone = 0,
        EdgeLeft = 1,
        EdgeRight = 2,
        EdgeTop = 4,
        EdgeBottom = 8
    };

    int detectEdge(const QPoint& pos) const;
    void updateCursorForPos(const QPoint& pos);
    void rebuildButtonStyle();
    void rebuildGlassCache();
    void scheduleGlassRebuild();
    QRect computeSnapRect(const QPoint& localCursorPos) const;

    QString instanceId_;
    QString appKey_;
    QString title_;
    int minW_ = 320;
    int minH_ = 240;
    const DesktopCustomization* prefs_ = nullptr;
    std::function<const QImage&()> sceneProvider_;

    QWidget* titleBar_ = nullptr;
    QWidget* btnContainer_ = nullptr;
    QPushButton* closeBtn_ = nullptr;
    QPushButton* minBtn_ = nullptr;
    QPushButton* maxBtn_ = nullptr;
    QLabel* titleLabel_ = nullptr;
    QWidget* contentHost_ = nullptr;
    QWidget* content_ = nullptr;

    bool focused_ = true;
    bool minimized_ = false;
    bool maximized_ = false;
    bool snapped_ = false;
    QRect normalGeom_;
    QRect safeArea_;

    bool dragging_ = false;
    QPoint dragOffset_;
    QRect pendingSnapRect_;
    int resizeEdges_ = EdgeNone;
    QPoint resizeStartGlobal_;
    QRect resizeStartGeom_;

    QTimer* glassDebounceTimer_ = nullptr;
    QImage glassFrameCache_;
    QRect lastGlassGeom_;
    QString lastGlassSig_;
};

} // namespace chapri
