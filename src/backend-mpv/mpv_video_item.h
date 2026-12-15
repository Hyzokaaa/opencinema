// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QPointer>
#include <QQuickFramebufferObject>
#include <QTimer>
#include <QtQmlIntegration/qqmlintegration.h>

#include <memory>

namespace ol {

class MpvBackend;
class MpvHandle;

// QML "VideoSurface": draws an MpvBackend through the libmpv OpenGL render
// API. QML only hands it the opaque backend object (PlayerVm.engine); it
// never calls the backend. Requires the scene graph to run on OpenGL.
class MpvVideoItem : public QQuickFramebufferObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(VideoSurface)

    Q_PROPERTY(QObject *backend READ backend WRITE setBackend NOTIFY backendChanged)
    // Height, in item pixels, that something covers at the bottom of the
    // video (the floating control bar): subtitles rise above it.
    Q_PROPERTY(qreal bottomInset READ bottomInset WRITE setBottomInset NOTIFY bottomInsetChanged)

public:
    explicit MpvVideoItem(QQuickItem *parent = nullptr);
    ~MpvVideoItem() override;

    Renderer *createRenderer() const override;

    QObject *backend() const;
    void setBackend(QObject *backend);

    qreal bottomInset() const { return m_bottomInset; }
    void setBottomInset(qreal inset);

    // mpv's sub-pos for subtitles where they belong (100 = bottom).
    static constexpr int kSubtitleBottom = 100;

    // Read by the renderer in synchronize() (GUI thread blocked).
    std::shared_ptr<MpvHandle> handle() const { return m_handle; }
    // Something is loaded: render it; otherwise the surface is cleared.
    bool hasMedia() const;
    // Size to render at, in device pixels. While the window is being resized
    // it stays put (the last frame is scaled, which is cheap) and catches up
    // once resizing pauses: a new framebuffer per pixel of drag is what makes
    // live resizing stutter.
    QSize renderSize() const { return m_renderSize; }

    static constexpr int kResizeSettleMs = 100;

protected:
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;

Q_SIGNALS:
    void backendChanged();
    void bottomInsetChanged();

private:
    QPointer<MpvBackend> m_backend;
    std::shared_ptr<MpvHandle> m_handle;
    QSize m_renderSize;
    qreal m_bottomInset = 0;
    int m_appliedSubPos = kSubtitleBottom;

    void applySubtitlePosition();
    QTimer m_resizeSettle;
};

} // namespace ol
