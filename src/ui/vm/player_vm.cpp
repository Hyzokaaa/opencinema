// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "player_vm.h"

#include "i_player_backend.h"
#include "player_state.h"

namespace oc {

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
    connect(m_state, &PlayerState::videoInfoChanged, this, &PlayerVm::statsChanged);
    connect(m_state, &PlayerState::engineInfoChanged, this, &PlayerVm::statsChanged);
    connect(m_state, &PlayerState::positionChanged, this, &PlayerVm::statsChanged);
    connect(m_state, &PlayerState::durationChanged, this, &PlayerVm::statsChanged);

    connect(backend, &IPlayerBackend::fileLoaded, this, &PlayerVm::fileLoaded);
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

void PlayerVm::open(const QUrl &url)
{
    if (!m_backend)
        return;
    setError({});
    const MediaSource source = MediaSource::fromUrl(url);
    m_backend->load(source).then(this, [this, source](const Result<void> &r) {
        if (!r && r.error().code != Error::Code::Cancelled)
            setError(QStringLiteral("%1: %2").arg(source.fileName(), r.error().message));
    });
}

void PlayerVm::stop()
{
    if (m_backend)
        m_backend->stop();
}

void PlayerVm::togglePause()
{
    if (m_backend)
        m_backend->setPaused(!m_state->paused());
}

void PlayerVm::seekRelative(double seconds)
{
    if (m_backend)
        m_backend->seek(seconds, SeekMode::Relative);
}

void PlayerVm::seekAbsolute(double seconds)
{
    if (m_backend)
        m_backend->seek(seconds, SeekMode::Absolute);
}

void PlayerVm::setError(const QString &error)
{
    if (m_error == error)
        return;
    m_error = error;
    Q_EMIT errorChanged();
}

} // namespace oc
