// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "player_vm.h"

#include "frame_capture.h"
#include "i_player_backend.h"
#include "player_state.h"

#include <QFileInfo>

#include <algorithm>

namespace ol {

namespace {

QVariantList toVariant(const QList<Track> &tracks)
{
    QVariantList out;
    for (const Track &t : tracks)
        out.append(QVariantMap{
            {QStringLiteral("id"), t.id},
            {QStringLiteral("label"), trackLabel(t)},
            {QStringLiteral("shortName"), trackShortName(t)},
            {QStringLiteral("codec"), t.codec},
            {QStringLiteral("external"), t.external},
            {QStringLiteral("selected"), t.selected},
        });
    return out;
}

QString selectedShortName(const QList<Track> &tracks)
{
    const auto it = std::ranges::find_if(tracks, &Track::selected);
    if (it == tracks.end())
        return {};
    if (QString name = trackShortName(*it); !name.isEmpty())
        return name;
    // No language: the format says more than a number ("ASS", "SRT").
    if (!it->codec.isEmpty() && it->codec.size() <= 4)
        return it->codec.toUpper();
    return QStringLiteral("#%1").arg(it->id);
}

} // namespace

PlayerVm::PlayerVm(IPlayerBackend *backend, QObject *parent)
    : QObject(parent)
    , m_backend(backend)
    , m_state(backend->state())
{
    connect(m_state, &PlayerState::hasMediaChanged, this, &PlayerVm::hasMediaChanged);
    connect(m_state, &PlayerState::pausedChanged, this, &PlayerVm::pausedChanged);
    connect(m_state, &PlayerState::positionChanged, this, &PlayerVm::positionChanged);
    connect(m_state, &PlayerState::durationChanged, this, &PlayerVm::durationChanged);
    connect(m_state, &PlayerState::mediaTitleChanged, this, &PlayerVm::titleChanged);
    connect(m_state, &PlayerState::mediaLocationChanged, this, &PlayerVm::titleChanged);
    connect(m_state, &PlayerState::videoInfoChanged, this, &PlayerVm::statsChanged);
    connect(m_state, &PlayerState::engineInfoChanged, this, &PlayerVm::statsChanged);
    connect(m_state, &PlayerState::positionChanged, this, &PlayerVm::statsChanged);
    connect(m_state, &PlayerState::durationChanged, this, &PlayerVm::statsChanged);
    connect(m_state, &PlayerState::volumeChanged, this, &PlayerVm::volumeChanged);
    connect(m_state, &PlayerState::mutedChanged, this, &PlayerVm::mutedChanged);
    connect(m_state, &PlayerState::speedChanged, this, &PlayerVm::speedChanged);
    connect(m_state, &PlayerState::subtitleDelayChanged, this, &PlayerVm::subtitleDelayChanged);
    connect(m_state, &PlayerState::audioDelayChanged, this, &PlayerVm::audioDelayChanged);
    connect(m_state, &PlayerState::tracksChanged, this, &PlayerVm::tracksChanged);

    connect(backend, &IPlayerBackend::fileLoaded, this, [this] {
        setError({});
        Q_EMIT fileLoaded();
    });
    connect(backend, &IPlayerBackend::endOfFile, this, &PlayerVm::endOfFile);
    connect(backend, &IPlayerBackend::playbackFailed, this, &PlayerVm::setError);
}

bool PlayerVm::hasMedia() const
{
    return m_state->hasMedia();
}

bool PlayerVm::paused() const
{
    return m_state->paused();
}

double PlayerVm::position() const
{
    return m_state->position();
}

double PlayerVm::duration() const
{
    return m_state->duration();
}

QString PlayerVm::title() const
{
    // The file name, not the title stored inside the file: release groups
    // often put their own advertising there.
    const QString location = m_state->mediaLocation();
    if (!location.isEmpty() && !location.contains(QLatin1String("://")))
        return QFileInfo(location).completeBaseName();
    return m_state->mediaTitle();
}

QVariantMap PlayerVm::stats() const
{
    return {
        {QStringLiteral("hwdec"), m_state->hwdecCurrent()},
        {QStringLiteral("codec"), m_state->videoCodec()},
        {QStringLiteral("width"), m_state->videoWidth()},
        {QStringLiteral("height"), m_state->videoHeight()},
        {QStringLiteral("pixelFormat"), m_state->pixelFormat()},
        {QStringLiteral("fps"), m_state->estimatedFps()},
        {QStringLiteral("droppedFrames"), m_state->droppedFrames()},
        {QStringLiteral("decoderDroppedFrames"), m_state->decoderDroppedFrames()},
        {QStringLiteral("engineVersion"), m_state->engineVersion()},
        {QStringLiteral("ffmpegVersion"), m_state->ffmpegVersion()},
    };
}

QObject *PlayerVm::engine() const
{
    return m_backend;
}

double PlayerVm::volume() const
{
    return m_state->volume();
}

double PlayerVm::maxVolume() const
{
    return IPlayerBackend::kMaxVolume;
}

bool PlayerVm::muted() const
{
    return m_state->muted();
}

double PlayerVm::speed() const
{
    return m_state->speed();
}

double PlayerVm::subtitleDelay() const
{
    return m_state->subtitleDelay();
}

double PlayerVm::audioDelay() const
{
    return m_state->audioDelay();
}

QVariantList PlayerVm::audioTracks() const
{
    return toVariant(tracksOfType(m_state->tracks(), TrackType::Audio));
}

QVariantList PlayerVm::subtitleTracks() const
{
    return toVariant(tracksOfType(m_state->tracks(), TrackType::Subtitle));
}

QString PlayerVm::audioShortName() const
{
    return selectedShortName(tracksOfType(m_state->tracks(), TrackType::Audio));
}

QString PlayerVm::subtitleShortName() const
{
    return selectedShortName(tracksOfType(m_state->tracks(), TrackType::Subtitle));
}

bool PlayerVm::subtitleSelected() const
{
    return std::ranges::any_of(tracksOfType(m_state->tracks(), TrackType::Subtitle), &Track::selected);
}

void PlayerVm::setError(const QString &error)
{
    if (m_error == error)
        return;
    m_error = error;
    Q_EMIT errorChanged();
}

QString PlayerVm::frameFileName() const
{
    if (!m_state)
        return {};
    return FrameCapture::fileName(m_state->mediaLocation(), m_state->mediaTitle(), m_state->position());
}

} // namespace ol
