// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "mpv_video_item.h"

#include "mpv_handle.h"

#include <QGuiApplication>
#include <QLoggingCategory>
#include <QOpenGLContext>
#include <QOpenGLFramebufferObject>
#include <QQuickOpenGLUtils>

#include <mpv/client.h>
#include <mpv/render_gl.h>

#include <vector>

#ifdef Q_OS_LINUX
#include <fcntl.h>
#include <unistd.h>
#endif

Q_LOGGING_CATEGORY(lcVideo, "opencinema.video")

namespace oc {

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
    explicit MpvRenderer(std::shared_ptr<MpvHandle> mpv)
        : m_mpv(std::move(mpv))
    {
        if (!m_mpv)
            return;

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
        // VA-API interop is a DRM render node. OC_DRM_RENDER_NODE overrides
        // the default for multi-GPU machines.
        // TODO(phase 1): pick the node that matches the EGL device.
        const QByteArray node = qEnvironmentVariable("OC_DRM_RENDER_NODE",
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

    ~MpvRenderer() override
    {
        // Render thread, GL context current: required order is render
        // context first, core afterwards (when m_mpv's last ref drops).
        if (m_ctx)
            mpv_render_context_free(m_ctx);
#ifdef Q_OS_LINUX
        if (m_renderFd >= 0)
            ::close(m_renderFd);
#endif
    }

    QOpenGLFramebufferObject *createFramebufferObject(const QSize &size) override
    {
        return new QOpenGLFramebufferObject(size);
    }

    void render() override
    {
        if (!m_ctx)
            return;
        QOpenGLFramebufferObject *fbo = framebufferObject();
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
    std::shared_ptr<MpvHandle> m_mpv;
    mpv_render_context *m_ctx = nullptr;
    int m_renderFd = -1;
};

const QList<QByteArray> kObserved{
    "pause", "hwdec-current", "video-codec", "video-params", "estimated-vf-fps",
    "frame-drop-count", "decoder-frame-drop-count", "time-pos", "duration",
    "mpv-version", "ffmpeg-version",
};

} // namespace

MpvVideoItem::MpvVideoItem(QQuickItem *parent)
    : QQuickFramebufferObject(parent)
{
    QString error;
    m_mpv = MpvHandle::create(
        {
            {"vo", "libmpv"},
            {"hwdec", m_hwdec.toUtf8()},
            {"config", "no"},
            {"terminal", "yes"},
            // OC_MPV_MSG_LEVEL=all=v (or vd=debug,...) for diagnostics.
            {"msg-level", qEnvironmentVariable("OC_MPV_MSG_LEVEL", QStringLiteral("all=warn")).toUtf8()},
            {"idle", "yes"},
            {"keep-open", "yes"},
        },
        &error);
    if (!m_mpv) {
        setError(error);
        return;
    }

    connect(m_mpv.get(), &MpvHandle::renderUpdateRequested, this, &QQuickItem::update);
    connect(m_mpv.get(), &MpvHandle::renderContextReady, this, [this] {
        m_renderReady = true;
        load();
    });
    connect(m_mpv.get(), &MpvHandle::propertyChanged, this, &MpvVideoItem::onPropertyChanged);
    connect(m_mpv.get(), &MpvHandle::fileLoaded, this, &MpvVideoItem::fileLoaded);
    connect(m_mpv.get(), &MpvHandle::endFile, this, [this](int reason, int error) {
        if (reason == MPV_END_FILE_REASON_ERROR)
            setError(QString::fromUtf8(mpv_error_string(error)));
        else if (reason == MPV_END_FILE_REASON_EOF)
            Q_EMIT endOfFile();
    });
    connect(m_mpv.get(), &MpvHandle::requestFailed, this, [this](const QString &what, const QString &err) {
        setError(what + QStringLiteral(": ") + err);
    });

    for (const auto &name : kObserved)
        m_mpv->observeProperty(name);
}

MpvVideoItem::~MpvVideoItem()
{
    // Drop our reference; the renderer may still hold one until the render
    // thread has freed the render context.
    if (m_mpv)
        disconnect(m_mpv.get(), nullptr, this, nullptr);
}

QQuickFramebufferObject::Renderer *MpvVideoItem::createRenderer() const
{
    return new MpvRenderer(m_mpv);
}

void MpvVideoItem::setSource(const QUrl &source)
{
    if (m_source == source)
        return;
    m_source = source;
    Q_EMIT sourceChanged();
    if (isComponentComplete())
        load();
}

void MpvVideoItem::setHwdec(const QString &hwdec)
{
    if (m_hwdec == hwdec)
        return;
    m_hwdec = hwdec;
    Q_EMIT hwdecChanged();
    if (m_mpv)
        m_mpv->setPropertyAsync("hwdec", m_hwdec);
}

void MpvVideoItem::togglePause()
{
    if (m_mpv)
        m_mpv->commandAsync({"cycle", "pause"});
}

void MpvVideoItem::seekRelative(double seconds)
{
    if (m_mpv)
        m_mpv->commandAsync({"seek", QByteArray::number(seconds), "relative"});
}

void MpvVideoItem::componentComplete()
{
    QQuickFramebufferObject::componentComplete();
    load();
}

void MpvVideoItem::load()
{
    if (!m_mpv || !m_renderReady || m_source.isEmpty())
        return;
    const QString target = m_source.isLocalFile() ? m_source.toLocalFile() : m_source.toString();
    m_mpv->commandAsync({"loadfile", target.toUtf8()});
}

void MpvVideoItem::onPropertyChanged(const QByteArray &name, const QVariant &value)
{
    if (name == "pause") {
        const bool p = value.toBool();
        if (p != m_paused) {
            m_paused = p;
            Q_EMIT pausedChanged();
        }
        return;
    }
    if (name == "hwdec-current" && value.isValid())
        qCInfo(lcVideo) << "hwdec-current:" << value.toString();
    m_stats.insert(QString::fromUtf8(name), value);
    Q_EMIT statsChanged();
}

void MpvVideoItem::setError(const QString &error)
{
    qCWarning(lcVideo) << error;
    m_error = error;
    Q_EMIT errorChanged();
}

} // namespace oc
