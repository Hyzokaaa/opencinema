// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "mpv_video_item.h"

#include "mpv_backend.h"
#include "mpv_handle.h"
#include "player_state.h"

#include <QGuiApplication>
#include <QLoggingCategory>
#include <QOpenGLContext>
#include <QOpenGLFramebufferObject>
#include <QOpenGLFunctions>
#include <QQuickOpenGLUtils>
#include <QQuickWindow>
#include <QtMath>

#include <mpv/client.h>
#include <mpv/render_gl.h>

#include <algorithm>
#include <vector>

#ifdef Q_OS_LINUX
#include <fcntl.h>
#include <unistd.h>
#endif

Q_LOGGING_CATEGORY(lcVideo, "ol.video")

namespace ol {

namespace {

void *getProcAddress(void *, const char *name)
{
    QOpenGLContext *ctx = QOpenGLContext::currentContext();
    return ctx ? reinterpret_cast<void *>(ctx->getProcAddress(name)) : nullptr;
}

void onRenderUpdate(void *ctx)
{
    static_cast<MpvHandle *>(ctx)->notifyRenderUpdate();
}

// Lives on the render thread. Holds a reference to the core so the render
// context is always freed before mpv_terminate_destroy().
class MpvRenderer final : public QQuickFramebufferObject::Renderer
{
public:
    ~MpvRenderer() override { release(); }

    // Render thread, GUI thread blocked, GL context current.
    void synchronize(QQuickFramebufferObject *item) override
    {
        m_showVideo = static_cast<MpvVideoItem *>(item)->hasMedia();
        const QSize wanted = static_cast<MpvVideoItem *>(item)->renderSize();
        if (!wanted.isEmpty() && wanted != m_wantedSize) {
            m_wantedSize = wanted;
            invalidateFramebufferObject(); // recreated at the new size before the next render
        }
        const auto handle = static_cast<MpvVideoItem *>(item)->handle();
        if (handle == m_mpv)
            return;
        release();
        m_mpv = handle;
        if (m_mpv)
            createContext();
    }

    QOpenGLFramebufferObject *createFramebufferObject(const QSize &size) override
    {
        return new QOpenGLFramebufferObject(m_wantedSize.isEmpty() ? size : m_wantedSize);
    }

    void render() override
    {
        QOpenGLFramebufferObject *fbo = framebufferObject();
        if (!m_ctx || !m_showVideo) {
            // Nothing loaded (stopped, failed): black, not the last frame,
            // which the framebuffer would otherwise keep showing.
            auto *gl = QOpenGLContext::currentContext()->functions();
            fbo->bind();
            gl->glClearColor(0.f, 0.f, 0.f, 1.f);
            gl->glClear(GL_COLOR_BUFFER_BIT);
            QQuickOpenGLUtils::resetOpenGLState();
            return;
        }
        mpv_opengl_fbo mpvFbo{static_cast<int>(fbo->handle()), fbo->width(), fbo->height(), 0};
        int flipY = 0;
        mpv_render_param params[] = {
            {MPV_RENDER_PARAM_OPENGL_FBO, &mpvFbo},
            {MPV_RENDER_PARAM_FLIP_Y, &flipY},
            {MPV_RENDER_PARAM_INVALID, nullptr},
        };
        mpv_render_context_render(m_ctx, params);
        QQuickOpenGLUtils::resetOpenGLState();
    }

private:
    void createContext()
    {
        mpv_opengl_init_params glInit{&getProcAddress, nullptr};
        std::vector<mpv_render_param> params{
            {MPV_RENDER_PARAM_API_TYPE, const_cast<char *>(MPV_RENDER_API_TYPE_OPENGL)},
            {MPV_RENDER_PARAM_OPENGL_INIT_PARAMS, &glInit},
        };

#ifdef Q_OS_LINUX
        // Native display handles let mpv use zero-copy VA-API interop.
        // (Nested: QT_CONFIG of a feature unknown on other OSes is an error.)
#if QT_CONFIG(xcb)
        if (auto *x11 = qGuiApp->nativeInterface<QNativeInterface::QX11Application>())
            params.push_back({MPV_RENDER_PARAM_X11_DISPLAY, x11->display()});
#endif
#if QT_CONFIG(wayland)
        if (auto *wl = qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>())
            params.push_back({MPV_RENDER_PARAM_WL_DISPLAY, wl->display()});
#endif

        // An LGPL libmpv has no X11 support, so on X11 the only route to
        // VA-API interop is a DRM render node. OL_DRM_RENDER_NODE overrides
        // the default for multi-GPU machines.
        // TODO(phase 1): pick the node that matches the EGL device.
        const QByteArray node = qEnvironmentVariable("OL_DRM_RENDER_NODE",
                                                     QStringLiteral("/dev/dri/renderD128")).toUtf8();
        m_renderFd = ::open(node.constData(), O_RDWR | O_CLOEXEC);
        mpv_opengl_drm_params_v2 drm{-1, -1, -1, nullptr, m_renderFd};
        if (m_renderFd >= 0)
            params.push_back({MPV_RENDER_PARAM_DRM_DISPLAY_V2, &drm});
#endif
        params.push_back({MPV_RENDER_PARAM_INVALID, nullptr});

        const int rc = mpv_render_context_create(&m_ctx, m_mpv->raw(), params.data());
        if (rc < 0) {
            qCWarning(lcVideo) << "mpv_render_context_create:" << mpv_error_string(rc);
            m_ctx = nullptr;
            return;
        }
        mpv_render_context_set_update_callback(m_ctx, &onRenderUpdate, m_mpv.get());
        m_mpv->notifyRenderContextReady();
    }

    // Required order: render context first, core afterwards (when the last
    // reference to m_mpv drops).
    void release()
    {
        if (m_ctx) {
            mpv_render_context_free(m_ctx);
            m_ctx = nullptr;
            m_mpv->notifyRenderContextDestroyed();
        }
#ifdef Q_OS_LINUX
        if (m_renderFd >= 0) {
            ::close(m_renderFd);
            m_renderFd = -1;
        }
#endif
        m_mpv.reset();
    }

    std::shared_ptr<MpvHandle> m_mpv;
    mpv_render_context *m_ctx = nullptr;
    bool m_showVideo = false;
    QSize m_wantedSize;
    int m_renderFd = -1;
};

} // namespace

MpvVideoItem::MpvVideoItem(QQuickItem *parent)
    : QQuickFramebufferObject(parent)
{
    // The renderer decides when the framebuffer follows the item (renderSize).
    setTextureFollowsItemSize(false);
    m_resizeSettle.setSingleShot(true);
    m_resizeSettle.setInterval(kResizeSettleMs);
    connect(&m_resizeSettle, &QTimer::timeout, this, [this] {
        const qreal dpr = window() ? window()->effectiveDevicePixelRatio() : 1.0;
        m_renderSize = (size() * dpr).toSize();
        update();
    });
}

void MpvVideoItem::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickFramebufferObject::geometryChange(newGeometry, oldGeometry);
    if (newGeometry.size() == oldGeometry.size())
        return;
    if (newGeometry.height() != oldGeometry.height())
        applySubtitlePosition();
    if (m_renderSize.isEmpty())
        m_resizeSettle.setInterval(0); // first layout: no reason to wait
    m_resizeSettle.start();
    m_resizeSettle.setInterval(kResizeSettleMs);
}

MpvVideoItem::~MpvVideoItem() = default;

void MpvVideoItem::setBottomInset(qreal inset)
{
    inset = std::max<qreal>(0, inset);
    if (qFuzzyCompare(inset + 1, m_bottomInset + 1))
        return;
    m_bottomInset = inset;
    applySubtitlePosition();
    Q_EMIT bottomInsetChanged();
}

void MpvVideoItem::applySubtitlePosition()
{
    if (!m_handle)
        return;
    // sub-pos, not sub-margin-y: ASS subtitles (most anime) ignore the margin
    // but follow the position, a percentage of the height (100 = bottom).
    const qreal h = height();
    const int pos = kSubtitleBottom - (h > 0 ? qCeil(m_bottomInset * 100.0 / h) : 0);
    if (pos == m_appliedSubPos)
        return;
    m_appliedSubPos = pos;
    m_handle->setProperty("sub-pos", qlonglong(pos));
}

QQuickFramebufferObject::Renderer *MpvVideoItem::createRenderer() const
{
    return new MpvRenderer;
}

bool MpvVideoItem::hasMedia() const
{
    return m_backend && m_backend->state()->hasMedia();
}

QObject *MpvVideoItem::backend() const
{
    return m_backend;
}

void MpvVideoItem::setBackend(QObject *backend)
{
    auto *mpvBackend = qobject_cast<MpvBackend *>(backend);
    if (backend && !mpvBackend)
        qCWarning(lcVideo) << "VideoSurface needs an MpvBackend, got" << backend;
    if (m_backend == mpvBackend)
        return;
    if (m_handle)
        disconnect(m_handle.get(), nullptr, this, nullptr);
    m_backend = mpvBackend;
    m_handle = mpvBackend ? mpvBackend->handle() : nullptr;
    if (m_handle)
        connect(m_handle.get(), &MpvHandle::renderUpdateRequested, this, &QQuickItem::update);
    if (mpvBackend)
        connect(mpvBackend->state(), &PlayerState::hasMediaChanged, this, &QQuickItem::update);
    m_appliedSubPos = kSubtitleBottom;
    applySubtitlePosition();
    Q_EMIT backendChanged();
    update();
}

} // namespace ol
