// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "mpv_backend.h"

#include "mpv_handle.h"
#include "player_state.h"

#include <QHash>
#include <QLoggingCategory>
#include <QVariantMap>

#include <mpv/client.h>

#include <algorithm>
#include <cmath>
#include <functional>

Q_LOGGING_CATEGORY(lcMpv, "ol.mpv")
Q_LOGGING_CATEGORY(lcBackend, "ol.backend")

namespace ol {

namespace {

constexpr int kPositionIntervalMs = 33;

// Fixed engine configuration (arquitectura.md §3). The user's
// ~/.config/mpv is never read.
MpvHandle::Options baseOptions(const MpvBackend::Options &o)
{
    MpvHandle::Options opts{
        {"config", "no"},
        {"terminal", "no"},
        {"input-default-bindings", "no"},
        {"input-vo-keyboard", "no"},
        {"idle", "yes"},
        {"keep-open", "yes"},
        // Built-in Lua scripts (osc, ytdl, stats, console): the UI is ours.
        // Not "ytdl=no": that option only exists in builds with Lua.
        {"load-scripts", "no"},
        {"hwdec", o.hwdec.toUtf8()},
        {"volume-max", QByteArray::number(IPlayerBackend::kMaxVolume)},
    };
    if (o.headless) {
        opts.append(qMakePair(QByteArray("vo"), QByteArray("null")));
        opts.append(qMakePair(QByteArray("ao"), QByteArray("null")));
    } else {
        opts.append(qMakePair(QByteArray("vo"), QByteArray("libmpv")));
    }
    return opts;
}

TrackList parseTracks(const QVariant &value)
{
    TrackList tracks;
    for (const QVariant &entry : value.toList()) {
        const QVariantMap m = entry.toMap();
        const QString type = m.value(QStringLiteral("type")).toString();
        Track t;
        if (type == QLatin1String("video"))
            t.type = TrackType::Video;
        else if (type == QLatin1String("audio"))
            t.type = TrackType::Audio;
        else if (type == QLatin1String("sub"))
            t.type = TrackType::Subtitle;
        else
            continue;
        t.id = m.value(QStringLiteral("id")).toInt();
        t.title = m.value(QStringLiteral("title")).toString();
        t.language = m.value(QStringLiteral("lang")).toString();
        t.codec = m.value(QStringLiteral("codec")).toString();
        t.selected = m.value(QStringLiteral("selected")).toBool();
        t.external = m.value(QStringLiteral("external")).toBool();
        t.externalFile = m.value(QStringLiteral("external-filename")).toString();
        tracks.append(t);
    }
    return tracks;
}

using Handler = std::function<void(PlayerState &, const QVariant &)>;

// Observed properties and how each one lands in PlayerState.
const QHash<QByteArray, Handler> &propertyTable()
{
    static const QHash<QByteArray, Handler> table{
        {"pause", [](PlayerState &s, const QVariant &v) { s.setPaused(v.toBool()); }},
        {"duration", [](PlayerState &s, const QVariant &v) { s.setDuration(v.toDouble()); }},
        {"media-title", [](PlayerState &s, const QVariant &v) { s.setMediaTitle(v.toString()); }},
        {"volume", [](PlayerState &s, const QVariant &v) { s.setVolume(v.toDouble()); }},
        {"mute", [](PlayerState &s, const QVariant &v) { s.setMuted(v.toBool()); }},
        {"speed", [](PlayerState &s, const QVariant &v) { s.setSpeed(v.toDouble()); }},
        {"sub-delay", [](PlayerState &s, const QVariant &v) { s.setSubtitleDelay(v.toDouble()); }},
        {"audio-delay", [](PlayerState &s, const QVariant &v) { s.setAudioDelay(v.toDouble()); }},
        {"hwdec-current", [](PlayerState &s, const QVariant &v) { s.setHwdecCurrent(v.toString()); }},
        {"video-codec", [](PlayerState &s, const QVariant &v) { s.setVideoCodec(v.toString()); }},
        {"video-params", [](PlayerState &s, const QVariant &v) {
             const QVariantMap p = v.toMap();
             s.setVideoWidth(p.value(QStringLiteral("w")).toInt());
             s.setVideoHeight(p.value(QStringLiteral("h")).toInt());
             s.setPixelFormat(p.value(QStringLiteral("pixelformat")).toString());
         }},
        {"estimated-vf-fps", [](PlayerState &s, const QVariant &v) { s.setEstimatedFps(v.toDouble()); }},
        {"frame-drop-count", [](PlayerState &s, const QVariant &v) { s.setDroppedFrames(v.toLongLong()); }},
        {"decoder-frame-drop-count", [](PlayerState &s, const QVariant &v) { s.setDecoderDroppedFrames(v.toLongLong()); }},
        {"track-list", [](PlayerState &s, const QVariant &v) { s.setTracks(parseTracks(v)); }},
        {"mpv-version", [](PlayerState &s, const QVariant &v) { s.setEngineVersion(v.toString()); }},
        {"ffmpeg-version", [](PlayerState &s, const QVariant &v) { s.setFfmpegVersion(v.toString()); }},
    };
    return table;
}

QByteArray seekModeName(SeekMode mode)
{
    switch (mode) {
    case SeekMode::Relative:
        return "relative";
    case SeekMode::Absolute:
        return "absolute";
    case SeekMode::AbsolutePercent:
        return "absolute-percent";
    }
    return "relative";
}

QByteArray trackProperty(TrackType type)
{
    switch (type) {
    case TrackType::Video:
        return "vid";
    case TrackType::Audio:
        return "aid";
    case TrackType::Subtitle:
        return "sid";
    }
    return "vid";
}

} // namespace

Result<std::unique_ptr<MpvBackend>> MpvBackend::create(const Options &options, QObject *parent)
{
    auto mpv = MpvHandle::create(baseOptions(options), options.logLevel);
    if (!mpv)
        return std::unexpected(mpv.error());
    return std::unique_ptr<MpvBackend>(new MpvBackend(std::move(*mpv), !options.headless, parent));
}

MpvBackend::MpvBackend(std::shared_ptr<MpvHandle> mpv, bool waitForRenderContext, QObject *parent)
    : IPlayerBackend(parent)
    , m_mpv(std::move(mpv))
    , m_state(new PlayerState(this))
    , m_waitForRenderContext(waitForRenderContext)
{
    m_positionTimer.setSingleShot(true);
    m_positionTimer.setInterval(kPositionIntervalMs);
    connect(&m_positionTimer, &QTimer::timeout, this, &MpvBackend::flushPosition);

    MpvHandle *h = m_mpv.get();
    connect(h, &MpvHandle::propertyChanged, this, &MpvBackend::onPropertyChanged);
    connect(h, &MpvHandle::endFile, this, &MpvBackend::onEndFile);
    connect(h, &MpvHandle::renderContextReady, this, &MpvBackend::onRenderContextReady);
    connect(h, &MpvHandle::renderContextDestroyed, this, [this] { m_renderReady = false; });
    connect(h, &MpvHandle::fileLoaded, this, [this] {
        // mpv's "path" property arrives after this event; listeners of
        // fileLoaded need the location now. Set here, not at loadfile time,
        // because the previous file's end (which resets state) comes first.
        m_state->setMediaLocation(m_loadingLocation);
        m_state->setHasMedia(true);
        finishLoad({});
        Q_EMIT fileLoaded();
    });
    connect(h, &MpvHandle::logMessage, this, [](const QString &prefix, const QString &level, const QString &text) {
        const QString line = QStringLiteral("[%1] %2").arg(prefix, text);
        if (level == QLatin1String("fatal") || level == QLatin1String("error") || level == QLatin1String("warn"))
            qCWarning(lcMpv).noquote() << line;
        else if (level == QLatin1String("info"))
            qCInfo(lcMpv).noquote() << line;
        else
            qCDebug(lcMpv).noquote() << line;
    });

    for (const QByteArray &name : propertyTable().keys())
        m_mpv->observeProperty(name);
    m_mpv->observeProperty("time-pos");
    m_mpv->observeProperty("eof-reached");
}

MpvBackend::~MpvBackend()
{
    finishLoad(fail(Error::Code::Cancelled, QStringLiteral("backend destroyed")));
    // m_mpv may outlive us while a renderer still holds it; stop talking to us.
    if (m_mpv)
        disconnect(m_mpv.get(), nullptr, this, nullptr);
}

QFuture<Result<void>> MpvBackend::load(const MediaSource &source)
{
    finishLoad(fail(Error::Code::Cancelled, QStringLiteral("superseded by a newer load")));
    m_endReported = false;
    ++m_loads;

    m_pendingLoad = std::make_shared<QPromise<Result<void>>>();
    m_pendingLoad->start();
    QFuture<Result<void>> future = m_pendingLoad->future();

    if (!source.isValid()) {
        finishLoad(fail(Error::Code::InvalidArgument, QStringLiteral("invalid media source")));
        return future;
    }

    if (m_waitForRenderContext && !m_renderReady)
        m_queuedLoad = source;
    else
        issueLoad(source);
    return future;
}

void MpvBackend::issueLoad(const MediaSource &source)
{
    m_queuedLoad.reset();
    m_loadingLocation = source.location;
    m_mpv->command({"loadfile", source.location.toUtf8()}).then(this, [this](const Result<QVariant> &r) {
        if (!r) {
            finishLoad(std::unexpected(r.error()));
            Q_EMIT playbackFailed(r.error().message);
        }
    });
}

void MpvBackend::finishLoad(Result<void> result)
{
    if (!m_pendingLoad)
        return;
    m_pendingLoad->addResult(std::move(result));
    m_pendingLoad->finish();
    m_pendingLoad.reset();
}

void MpvBackend::stop()
{
    m_queuedLoad.reset();
    finishLoad(fail(Error::Code::Cancelled, QStringLiteral("stopped")));
    m_mpv->command({"stop"});
}

void MpvBackend::setPaused(bool paused)
{
    m_mpv->setProperty("pause", paused);
}

void MpvBackend::seek(double value, SeekMode mode)
{
    // Past the end mpv stops on the last frame, and when paused it never
    // says the file is over: say it here, so the next file follows.
    const double duration = m_state->duration();
    const double target = mode == SeekMode::Relative          ? m_latestPosition + value
                          : mode == SeekMode::AbsolutePercent ? duration * value / 100.0
                                                              : value;
    const bool pastTheEnd = m_state->hasMedia() && duration > 0 && target >= duration;
    if (!pastTheEnd)
        m_endReported = false;
    m_mpv->command({"seek", QByteArray::number(value, 'f', 3), seekModeName(mode)})
        .then(this, [this, pastTheEnd, load = m_loads](const Result<QVariant> &) {
            // Not if another file is on its way meanwhile (the end may
            // already have started it).
            if (pastTheEnd && m_state->hasMedia() && load == m_loads)
                reportEnd();
        });
}

void MpvBackend::reportEnd()
{
    // While another file loads, an end is the old one's: already handled.
    if (m_pendingLoad || std::exchange(m_endReported, true))
        return;
    flushPosition();
    Q_EMIT endOfFile();
}

void MpvBackend::selectTrack(TrackType type, int id)
{
    m_mpv->setProperty(trackProperty(type), id < 0 ? QVariant(QStringLiteral("no")) : QVariant(qlonglong(id)));
}

void MpvBackend::setVolume(double percent)
{
    m_mpv->setProperty("volume", percent);
}

void MpvBackend::setMuted(bool muted)
{
    m_mpv->setProperty("mute", muted);
}

void MpvBackend::setSpeed(double factor)
{
    m_mpv->setProperty("speed", factor);
}

void MpvBackend::setSubtitleDelay(double seconds)
{
    m_mpv->setProperty("sub-delay", seconds);
}

void MpvBackend::setWithFallback(const char *name, const char *oldName, const QVariant &value)
{
    // mpv 0.38 renamed some options; older builds (Ubuntu 24.04) know only
    // the old name.
    m_mpv->setProperty(name, value).then(this, [this, oldName, value](const Result<QVariant> &r) {
        if (!r)
            m_mpv->setProperty(oldName, value);
    });
}

void MpvBackend::setAudioDelay(double seconds)
{
    m_mpv->setProperty("audio-delay", seconds);
}

void MpvBackend::setPicture(const PictureSettings &p)
{
    m_mpv->setProperty("video-aspect-override", p.aspect.isEmpty() ? QStringLiteral("-1") : p.aspect);
    // video-zoom is a power of two: 10 % a step.
    m_mpv->setProperty("video-zoom", std::log2(1.0 + p.zoom / 10.0));
    m_mpv->setProperty("panscan", p.fill ? 1.0 : 0.0);
    m_mpv->setProperty("video-rotate", qlonglong(((p.rotation % 360) + 360) % 360));
    m_mpv->setProperty("brightness", qlonglong(p.brightness));
    m_mpv->setProperty("contrast", qlonglong(p.contrast));
    m_mpv->setProperty("saturation", qlonglong(p.saturation));
}

void MpvBackend::setSubtitleCover(int percent)
{
    if (percent == m_subtitleCover)
        return;
    m_subtitleCover = percent;
    applySubtitlePosition();
}

void MpvBackend::applySubtitlePosition()
{
    // sub-pos, not sub-margin-y: ASS subtitles (most anime) ignore the margin
    // but follow the position, a percentage of the height (100 = bottom).
    // One place sets it, so the height chosen in Options and the room left
    // for the bar never undo each other. As text, which every mpv version
    // parses for its own type.
    const int pos = std::clamp(qRound(100.0 - m_subtitleRaise) - m_subtitleCover, 0, 100);
    m_mpv->setProperty("sub-pos", QString::number(pos));
}

void MpvBackend::setSubtitleStyle(const SubtitleStyle &style)
{
    using Background = SubtitleStyle::Background;
    m_mpv->setProperty("sub-scale", style.scale);
    m_mpv->setProperty("sub-font", style.font.isEmpty() ? QStringLiteral("sans-serif") : style.font);
    m_mpv->setProperty("sub-bold", style.bold);
    m_mpv->setProperty("sub-color", style.color);
    setWithFallback("sub-outline-size", "sub-border-size", style.border);
    setWithFallback("sub-outline-color", "sub-border-color", style.borderColor);
    m_mpv->setProperty("sub-shadow-offset", style.shadow ? 2.0 : 0.0);
    m_mpv->setProperty("sub-shadow-color", QStringLiteral("#c0000000"));
    // A box behind the text; the outline stays on the letters.
    // A box behind the text (mpv 0.38 and later; older ones ignore it).
    m_mpv->setProperty("sub-border-style", style.background == Background::None ? QStringLiteral("outline-and-shadow")
                                                                                 : QStringLiteral("background-box"));
    m_mpv->setProperty("sub-back-color", style.background == Background::Solid ? QStringLiteral("#000000")
                                                                                : QStringLiteral("#99000000"));
    m_subtitleRaise = style.raise;
    applySubtitlePosition();
    // "yes" keeps an ASS file's own style (only scaling applies); "force"
    // gives it ours.
    m_mpv->setProperty("sub-ass-override", style.overrideAss ? QStringLiteral("force") : QStringLiteral("yes"));
}

void MpvBackend::setPreferredSubtitleLanguages(const QStringList &tags)
{
    m_mpv->setProperty("slang", tags.join(QLatin1Char(',')));
}

void MpvBackend::addSubtitle(const MediaSource &source)
{
    m_mpv->command({"sub-add", source.location.toUtf8(), "select"}).then(this, [this](const Result<QVariant> &r) {
        if (!r)
            qCWarning(lcBackend).noquote() << "cannot add subtitle:" << r.error().message;
    });
}

QFuture<Result<void>> MpvBackend::saveFrame(const QString &path)
{
    // "video": the decoded frame at the video's own size, before scaling,
    // subtitles and OSD. PNG keeps it lossless, at full bit depth.
    return m_mpv->command({"screenshot-to-file", path.toUtf8(), "video"})
        .then([](const Result<QVariant> &r) -> Result<void> {
            if (!r)
                return std::unexpected(r.error());
            return {};
        });
}

QFuture<Result<QVariant>> MpvBackend::rawCommand(const QVariantList &args)
{
    QList<QByteArray> bytes;
    bytes.reserve(args.size());
    for (const QVariant &a : args)
        bytes.append(a.toString().toUtf8());
    return m_mpv->command(bytes);
}

void MpvBackend::onPropertyChanged(const QByteArray &name, const QVariant &value)
{
    if (name == "time-pos") {
        m_latestPosition = value.toDouble();
        if (!m_positionTimer.isActive())
            m_positionTimer.start();
        return;
    }
    if (name == "eof-reached") {
        if (value.toBool())
            reportEnd();
        else
            m_endReported = false;
        return;
    }
    if (name == "hwdec-current" && value.isValid() && value.toString() != m_state->hwdecCurrent())
        qCInfo(lcBackend) << "hwdec-current:" << value.toString();

    const auto &table = propertyTable();
    const auto it = table.find(name);
    if (it != table.end())
        it.value()(*m_state, value);
}

void MpvBackend::onEndFile(int reason, int error)
{
    // TODO(phase 1): match end-file to its loadfile via playlist_entry_id.
    if (reason == MPV_END_FILE_REASON_ERROR) {
        const QString message = QString::fromUtf8(mpv_error_string(error));
        qCWarning(lcBackend) << "playback failed:" << message;
        m_state->resetMedia();
        finishLoad(fail(Error::Code::Engine, message));
        Q_EMIT playbackFailed(message);
    } else if (reason == MPV_END_FILE_REASON_STOP || reason == MPV_END_FILE_REASON_QUIT) {
        m_state->resetMedia();
    }
}

void MpvBackend::onRenderContextReady()
{
    m_renderReady = true;
    if (m_queuedLoad)
        issueLoad(*m_queuedLoad);
}

void MpvBackend::flushPosition()
{
    m_positionTimer.stop();
    m_state->setPosition(m_latestPosition);
}

} // namespace ol
