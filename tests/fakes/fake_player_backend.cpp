// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "fake_player_backend.h"

#include "player_state.h"

#include <QFile>
#include <QPromise>

#include <algorithm>

namespace ol {

namespace {

template<typename T>
QFuture<T> ready(T value)
{
    QPromise<T> promise;
    promise.start();
    promise.addResult(std::move(value));
    promise.finish();
    return promise.future();
}

} // namespace

FakePlayerBackend::FakePlayerBackend(QObject *parent)
    : IPlayerBackend(parent)
    , m_state(new PlayerState(this))
{
    m_state->setEngineVersion(QStringLiteral("fake"));
}

QFuture<Result<void>> FakePlayerBackend::load(const MediaSource &source)
{
    ++m_loadCount;
    // Like mpv: the current file ends (state reset) before the next one loads.
    if (m_state->hasMedia())
        m_state->resetMedia();
    if (!source.isValid())
        return ready<Result<void>>(fail(Error::Code::InvalidArgument, QStringLiteral("invalid media source")));
    if (source.location.contains(QLatin1String("missing"))) {
        m_state->resetMedia();
        Q_EMIT playbackFailed(QStringLiteral("loading failed"));
        return ready<Result<void>>(fail(Error::Code::NotFound, QStringLiteral("loading failed")));
    }

    m_state->setMediaLocation(source.location);
    m_state->setMediaTitle(source.fileName());
    m_state->setDuration(kDuration);
    m_state->setPosition(0.0);
    // Like mpv, pause carries over from the previous file.
    m_state->setTracks({
        Track{TrackType::Video, 1, {}, {}, QStringLiteral("h264"), true, false},
        Track{TrackType::Audio, 1, {}, QStringLiteral("eng"), QStringLiteral("aac"), true, false},
        Track{TrackType::Subtitle, 1, {}, QStringLiteral("spa"), QStringLiteral("subrip"), false, false},
    });
    m_state->setHasMedia(true);
    Q_EMIT fileLoaded();
    return ready<Result<void>>({});
}

void FakePlayerBackend::stop()
{
    m_state->resetMedia();
}

void FakePlayerBackend::setPaused(bool paused)
{
    m_state->setPaused(paused);
}

void FakePlayerBackend::seek(double value, SeekMode mode)
{
    if (!m_state->hasMedia())
        return;
    double target = value;
    if (mode == SeekMode::Relative)
        target = m_state->position() + value;
    else if (mode == SeekMode::AbsolutePercent)
        target = m_state->duration() * value / 100.0;
    m_state->setPosition(std::clamp(target, 0.0, m_state->duration()));
    if (m_state->duration() > 0 && target >= m_state->duration())
        Q_EMIT endOfFile(); // as the contract says, paused or not
}

void FakePlayerBackend::selectTrack(TrackType type, int id)
{
    TrackList tracks = m_state->tracks();
    for (Track &t : tracks)
        if (t.type == type)
            t.selected = (t.id == id);
    m_state->setTracks(tracks);
}

void FakePlayerBackend::setVolume(double percent)
{
    m_state->setVolume(percent);
}

void FakePlayerBackend::setMuted(bool muted)
{
    m_state->setMuted(muted);
}

void FakePlayerBackend::setSpeed(double factor)
{
    m_state->setSpeed(factor);
}

void FakePlayerBackend::setAudioDelay(double seconds)
{
    m_state->setAudioDelay(seconds);
}

void FakePlayerBackend::setSubtitleDelay(double seconds)
{
    m_state->setSubtitleDelay(seconds);
}

void FakePlayerBackend::addSubtitle(const MediaSource &source)
{
    TrackList tracks = m_state->tracks();
    int id = 1;
    for (Track &t : tracks) {
        if (t.type != TrackType::Subtitle)
            continue;
        t.selected = false;
        id = std::max(id, t.id + 1);
    }
    tracks.append(Track{TrackType::Subtitle, id, source.fileName(), {}, QStringLiteral("subrip"), true, true, source.location});
    m_state->setTracks(tracks);
}

QFuture<Result<void>> FakePlayerBackend::saveFrame(const QString &path)
{
    if (failFrames)
        return ready<Result<void>>(fail(Error::Code::Engine, QStringLiteral("no frame")));
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write("frame") != 5)
        return ready<Result<void>>(fail(Error::Code::Unknown, file.errorString()));
    return ready<Result<void>>({});
}

QFuture<Result<QVariant>> FakePlayerBackend::rawCommand(const QVariantList &args)
{
    m_rawCommands.append(args);
    return ready<Result<QVariant>>(QVariant());
}

void FakePlayerBackend::advance(double seconds)
{
    if (!m_state->hasMedia() || m_state->paused())
        return;
    const double next = std::min(m_state->position() + seconds, m_state->duration());
    m_state->setPosition(next);
    if (next >= m_state->duration())
        Q_EMIT endOfFile();
}

} // namespace ol
