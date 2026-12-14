// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "playback_actions.h"

#include "action_registry.h"
#include "i_player_backend.h"
#include "osd.h"
#include "player_state.h"

#include <QCoreApplication>

#include <algorithm>
#include <cmath>

namespace oc {

namespace {

QString tr(const char *text)
{
    return QCoreApplication::translate("PlaybackActions", text);
}

QString describe(const Track &t)
{
    QStringList parts;
    if (!t.title.isEmpty())
        parts << t.title;
    if (!t.language.isEmpty())
        parts << t.language;
    if (parts.isEmpty())
        parts << QStringLiteral("#%1").arg(t.id);
    if (!t.codec.isEmpty())
        parts << QStringLiteral("(%1)").arg(t.codec);
    return parts.join(QLatin1Char(' '));
}

QList<Track> tracksOf(const PlayerState &state, TrackType type)
{
    QList<Track> out;
    for (const Track &t : state.tracks())
        if (t.type == type)
            out.append(t);
    std::ranges::sort(out, {}, &Track::id);
    return out;
}

} // namespace

PlaybackActions::PlaybackActions(IPlayerBackend *backend, Osd *osd, QObject *parent)
    : QObject(parent)
    , m_backend(backend)
    , m_osd(osd)
    , m_targetVolume(backend->state()->volume())
    , m_targetSpeed(backend->state()->speed())
{
    // Changes from elsewhere (engine defaults, other UI) become the new base.
    connect(backend->state(), &PlayerState::volumeChanged, this,
            [this] { m_targetVolume = m_backend->state()->volume(); });
    connect(backend->state(), &PlayerState::speedChanged, this,
            [this] { m_targetSpeed = m_backend->state()->speed(); });
}

Result<void> PlaybackActions::registerInto(ActionRegistry &registry)
{
    const auto whenMedia = [this] { return hasMedia(); };
    const QList<Action> actions{
        {QStringLiteral("playback.togglePause"), tr("Play/Pause"),
         [this](const QVariant &) {
             const bool pause = !m_backend->state()->paused();
             m_backend->setPaused(pause);
             m_osd->show(pause ? tr("Paused") : tr("Playing"));
         },
         whenMedia},
        {QStringLiteral("playback.seek"), tr("Seek"),
         [this](const QVariant &arg) { m_backend->seek(arg.toDouble(), SeekMode::Relative); }, whenMedia},
        {QStringLiteral("playback.stop"), tr("Stop"), [this](const QVariant &) { m_backend->stop(); }, whenMedia},
        {QStringLiteral("playback.speedStep"), tr("Change speed"),
         [this](const QVariant &arg) { stepSpeed(arg.toDouble()); }, whenMedia},
        {QStringLiteral("playback.speedReset"), tr("Normal speed"), [this](const QVariant &) { setSpeed(1.0); },
         whenMedia},
        {QStringLiteral("audio.volumeStep"), tr("Change volume"),
         [this](const QVariant &arg) { stepVolume(arg.toDouble()); }, {}},
        {QStringLiteral("audio.toggleMute"), tr("Mute"), [this](const QVariant &) { toggleMute(); }, {}},
        {QStringLiteral("tracks.cycleAudio"), tr("Next audio track"), [this](const QVariant &) { cycleAudio(); },
         whenMedia},
        {QStringLiteral("tracks.cycleSubtitle"), tr("Next subtitle track"),
         [this](const QVariant &) { cycleSubtitle(); }, whenMedia},
    };
    for (const Action &a : actions)
        if (auto r = registry.add(a); !r)
            return r;
    return {};
}

void PlaybackActions::stepVolume(double delta)
{
    m_targetVolume = std::clamp(m_targetVolume + delta, 0.0, IPlayerBackend::kMaxVolume);
    m_backend->setVolume(m_targetVolume);
    if (m_backend->state()->muted() && delta > 0)
        m_backend->setMuted(false);
    m_osd->show(tr("Volume %1%").arg(std::lround(m_targetVolume)));
}

void PlaybackActions::toggleMute()
{
    const bool mute = !m_backend->state()->muted();
    m_backend->setMuted(mute);
    m_osd->show(mute ? tr("Muted") : tr("Volume %1%").arg(std::lround(m_targetVolume)));
}

void PlaybackActions::stepSpeed(double delta)
{
    // Round to the step so repeated 0.1 additions do not drift (1.2000000002).
    setSpeed(std::round((m_targetSpeed + delta) * 100.0) / 100.0);
}

void PlaybackActions::setSpeed(double factor)
{
    m_targetSpeed = std::clamp(factor, kMinSpeed, kMaxSpeed);
    m_backend->setSpeed(m_targetSpeed);
    m_osd->show(tr("Speed %1×").arg(m_targetSpeed, 0, 'f', 2));
}

void PlaybackActions::cycleAudio()
{
    const QList<Track> tracks = tracksOf(*m_backend->state(), TrackType::Audio);
    if (tracks.isEmpty()) {
        m_osd->show(tr("No audio tracks"));
        return;
    }
    const auto current = std::ranges::find_if(tracks, &Track::selected);
    const auto next = (current == tracks.end() || std::next(current) == tracks.end()) ? tracks.begin()
                                                                                      : std::next(current);
    m_backend->selectTrack(TrackType::Audio, next->id);
    m_osd->show(tr("Audio: %1").arg(describe(*next)));
}

void PlaybackActions::cycleSubtitle()
{
    // Order: first … last → off → first.
    const QList<Track> tracks = tracksOf(*m_backend->state(), TrackType::Subtitle);
    if (tracks.isEmpty()) {
        m_osd->show(tr("No subtitles"));
        return;
    }
    const auto current = std::ranges::find_if(tracks, &Track::selected);
    if (current == tracks.end()) {
        m_backend->selectTrack(TrackType::Subtitle, tracks.first().id);
        m_osd->show(tr("Subtitles: %1").arg(describe(tracks.first())));
    } else if (std::next(current) == tracks.end()) {
        m_backend->selectTrack(TrackType::Subtitle, -1);
        m_osd->show(tr("Subtitles: off"));
    } else {
        const Track &next = *std::next(current);
        m_backend->selectTrack(TrackType::Subtitle, next.id);
        m_osd->show(tr("Subtitles: %1").arg(describe(next)));
    }
}

bool PlaybackActions::hasMedia() const
{
    return m_backend->state()->hasMedia();
}

} // namespace oc
