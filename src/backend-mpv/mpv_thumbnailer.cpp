// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "mpv_thumbnailer.h"

#include "mpv_handle.h"

#include <QLoggingCategory>
#include <QVariantMap>

Q_LOGGING_CATEGORY(lcThumbs, "ol.thumbnails")

namespace ol {

Result<std::unique_ptr<MpvThumbnailer>> MpvThumbnailer::create(QObject *parent)
{
    const MpvHandle::Options options{
        {"config", "no"},
        {"terminal", "no"},
        {"input-default-bindings", "no"},
        {"load-scripts", "no"},
        {"idle", "yes"},
        {"keep-open", "always"},
        {"pause", "yes"},
        {"vo", "null"},
        {"ao", "null"},
        {"aid", "no"},
        {"sid", "no"},
        {"hwdec", "no"},
        {"hr-seek", "no"},
        {"cache", "no"},
        {"demuxer-readahead-secs", "0"},
        {"vd-lavc-skiploopfilter", "all"},
        {"vd-lavc-fast", "yes"},
        {"vd-lavc-threads", "2"},
        {"sws-scaler", "fast-bilinear"},
        {"vf", "scale=w=" + QByteArray::number(kWidth) + ":h=-2"},
    };
    auto handle = MpvHandle::create(options, "warn");
    if (!handle)
        return std::unexpected(handle.error());
    return std::unique_ptr<MpvThumbnailer>(new MpvThumbnailer(std::move(*handle), parent));
}

MpvThumbnailer::MpvThumbnailer(std::shared_ptr<MpvHandle> handle, QObject *parent)
    : IThumbnailer(parent)
    , m_handle(std::move(handle))
{
    m_watchdog.setSingleShot(true);
    m_watchdog.setInterval(3000);
    connect(&m_watchdog, &QTimer::timeout, this, [this] {
        qCDebug(lcThumbs) << "no picture in time, going on";
        finish();
    });
    connect(m_handle.get(), &MpvHandle::fileLoaded, this, [this] {
        m_loaded = true;
        next();
    });
    connect(m_handle.get(), &MpvHandle::playbackRestarted, this, [this] {
        if (m_waitingForFrame)
            take();
    });
}

MpvThumbnailer::~MpvThumbnailer() = default;

void MpvThumbnailer::setSource(const QString &location)
{
    if (location == m_source)
        return;
    m_source = location;
    ++m_generation;
    m_loaded = false;
    m_busy = false;
    m_waitingForFrame = false;
    m_pending = std::nan("");
    m_watchdog.stop();
    if (location.isEmpty())
        m_handle->command({"stop"});
    else
        m_handle->command({"loadfile", location.toUtf8(), "replace"});
}

void MpvThumbnailer::request(double seconds)
{
    if (m_source.isEmpty())
        return;
    m_pending = seconds;
    next();
}

void MpvThumbnailer::next()
{
    if (m_busy || !m_loaded || std::isnan(m_pending))
        return;
    m_busy = true;
    m_current = m_pending;
    m_pending = std::nan("");
    m_waitingForFrame = true;
    m_watchdog.start();
    const quint64 generation = m_generation;
    m_handle->command({"seek", QByteArray::number(m_current, 'f', 2), "absolute+keyframes"})
        .then(this, [this, generation](const Result<QVariant> &r) {
            if (generation == m_generation && !r)
                finish();
        });
}

void MpvThumbnailer::take()
{
    m_waitingForFrame = false;
    const quint64 generation = m_generation;
    const double position = m_current;
    m_handle->command({"screenshot-raw", "video"}).then(this, [this, generation, position](const Result<QVariant> &r) {
        if (generation != m_generation)
            return;
        if (r) {
            const QVariantMap m = r->toMap();
            Thumbnail t{position, m.value(QStringLiteral("w")).toInt(), m.value(QStringLiteral("h")).toInt(),
                        m.value(QStringLiteral("stride")).toInt(), m.value(QStringLiteral("data")).toByteArray()};
            const bool fourBytes = m.value(QStringLiteral("format")).toString() == QLatin1String("bgr0");
            if (fourBytes && t.width > 0 && t.height > 0 && t.pixels.size() >= qsizetype(t.stride) * t.height)
                Q_EMIT ready(t);
            else
                qCDebug(lcThumbs) << "unexpected picture" << m.value(QStringLiteral("format")) << t.width << t.height;
        }
        finish();
    });
}

void MpvThumbnailer::finish()
{
    m_watchdog.stop();
    m_waitingForFrame = false;
    m_busy = false;
    next();
}

} // namespace ol
