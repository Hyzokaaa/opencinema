// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "playback_actions.h"

#include "action_registry.h"
#include "i_player_backend.h"
#include "osd.h"
#include "player_state.h"

#include <QCoreApplication>
#include <QUrl>

#include <algorithm>
#include <cmath>

namespace ol {

namespace {

QString describe(const Track &t)
{
    const QString label = trackLabel(t);
    return t.codec.isEmpty() ? label : QStringLiteral("%1 (%2)").arg(label, t.codec);
}

// Accepts a QUrl (dialogs, drag and drop) or a path / URL string.
MediaSource sourceFrom(const QVariant &location)
{
    if (location.metaType() == QMetaType::fromType<QUrl>())
        return MediaSource::fromUrl(location.toUrl());
    const QString text = location.toString().trimmed();
    if (text.isEmpty())
        return {};
    if (text.contains(QLatin1String("://")) && !text.startsWith(QLatin1String("file://")))
        return MediaSource{text}; // av://, http://… kept verbatim
    return MediaSource::fromUrl(QUrl::fromUserInput(text, {}, QUrl::AssumeLocalFile));
}

QString signedSeconds(double seconds)
{
    return QStringLiteral("%1%2 s").arg(seconds > 0 ? QStringLiteral("+") : QString()).arg(seconds, 0, 'f', 2);
}

} // namespace

PlaybackActions::PlaybackActions(IPlayerBackend *backend, Osd *osd, QObject *parent)
    : QObject(parent)
    , m_backend(backend)
    , m_osd(osd)
    , m_targetVolume(backend->state()->volume())
    , m_targetSpeed(backend->state()->speed())
    , m_targetSubtitleDelay(backend->state()->subtitleDelay())
    , m_targetAudioDelay(backend->state()->audioDelay())
{
    // Changes from elsewhere (engine defaults, other UI) become the new base.
    connect(backend->state(), &PlayerState::volumeChanged, this,
            [this] { m_targetVolume = m_backend->state()->volume(); });
    connect(backend->state(), &PlayerState::speedChanged, this,
            [this] { m_targetSpeed = m_backend->state()->speed(); });
    connect(backend->state(), &PlayerState::subtitleDelayChanged, this,
            [this] { m_targetSubtitleDelay = m_backend->state()->subtitleDelay(); });
    connect(backend->state(), &PlayerState::audioDelayChanged, this,
            [this] { m_targetAudioDelay = m_backend->state()->audioDelay(); });
}

Result<void> PlaybackActions::registerInto(ActionRegistry &registry)
{
    const auto whenMedia = [this] { return hasMedia(); };
    const QList<Action> actions{
        {QStringLiteral("file.open"), QStringLiteral(QT_TR_NOOP("Open")), [this](const QVariant &arg) { open(arg); }, {}},
        // Double click: play/pause, or pick a video when nothing is loaded.
        {QStringLiteral("playback.activate"), QStringLiteral(QT_TR_NOOP("Play/Pause or open")),
         [this, &registry](const QVariant &) {
             if (hasMedia())
                 registry.trigger(QStringLiteral("playback.togglePause"));
             else
                 registry.trigger(QStringLiteral("file.openDialog"));
         },
         {}},
        {QStringLiteral("playback.togglePause"), QStringLiteral(QT_TR_NOOP("Play/Pause")),
         [this](const QVariant &) {
             const bool pause = !m_backend->state()->paused();
             m_backend->setPaused(pause);
             m_osd->show(pause ? QStringLiteral(QT_TR_NOOP("Paused")) : QStringLiteral(QT_TR_NOOP("Playing")));
         },
         whenMedia},
        // Pause without a toggle (and without an OSD message): for when the
        // window goes out of the way.
        {QStringLiteral("playback.pause"), QStringLiteral(QT_TR_NOOP("Pause")),
         [this](const QVariant &) { m_backend->setPaused(true); }, whenMedia},
        {QStringLiteral("playback.seek"), QStringLiteral(QT_TR_NOOP("Seek")),
         [this](const QVariant &arg) { m_backend->seek(arg.toDouble(), SeekMode::Relative); }, whenMedia},
        {QStringLiteral("playback.seekTo"), QStringLiteral(QT_TR_NOOP("Go to time")),
         [this](const QVariant &arg) { m_backend->seek(std::max(0.0, arg.toDouble()), SeekMode::Absolute); },
         whenMedia},
        {QStringLiteral("playback.stop"), QStringLiteral(QT_TR_NOOP("Stop")), [this](const QVariant &) { m_backend->stop(); }, whenMedia},
        {QStringLiteral("playback.speedStep"), QStringLiteral(QT_TR_NOOP("Change speed")),
         [this](const QVariant &arg) { stepSpeed(arg.toDouble()); }, whenMedia},
        {QStringLiteral("playback.speedReset"), QStringLiteral(QT_TR_NOOP("Normal speed")), [this](const QVariant &) { setSpeed(1.0); },
         whenMedia},
        {QStringLiteral("playback.setSpeed"), QStringLiteral(QT_TR_NOOP("Speed")), [this](const QVariant &arg) { setSpeed(arg.toDouble()); },
         whenMedia},
        {QStringLiteral("audio.setVolume"), QStringLiteral(QT_TR_NOOP("Volume")), [this](const QVariant &arg) { setVolume(arg.toDouble()); },
         {}},
        {QStringLiteral("audio.volumeStep"), QStringLiteral(QT_TR_NOOP("Change volume")),
         [this](const QVariant &arg) { stepVolume(arg.toDouble()); }, {}},
        {QStringLiteral("audio.toggleMute"), QStringLiteral(QT_TR_NOOP("Mute")), [this](const QVariant &) { toggleMute(); }, {}},
        {QStringLiteral("tracks.cycleAudio"), QStringLiteral(QT_TR_NOOP("Next audio track")), [this](const QVariant &) { cycleAudio(); },
         whenMedia},
        {QStringLiteral("tracks.cycleSubtitle"), QStringLiteral(QT_TR_NOOP("Next subtitle track")),
         [this](const QVariant &) { cycleSubtitle(); }, whenMedia},
        {QStringLiteral("tracks.selectAudio"), QStringLiteral(QT_TR_NOOP("Audio track")),
         [this](const QVariant &arg) { selectTrack(TrackType::Audio, arg.toInt()); }, whenMedia},
        {QStringLiteral("tracks.selectSubtitle"), QStringLiteral(QT_TR_NOOP("Subtitle track")),
         [this](const QVariant &arg) { selectTrack(TrackType::Subtitle, arg.toInt()); }, whenMedia},
        {QStringLiteral("subtitles.load"), QStringLiteral(QT_TR_NOOP("Load subtitle file")),
         [this](const QVariant &arg) { addSubtitle(arg); }, whenMedia},
        {QStringLiteral("subtitles.delayStep"), QStringLiteral(QT_TR_NOOP("Subtitle delay")),
         [this](const QVariant &arg) { setSubtitleDelay(m_targetSubtitleDelay + arg.toDouble()); },
         whenMedia},
        {QStringLiteral("subtitles.delayReset"), QStringLiteral(QT_TR_NOOP("Reset subtitle delay")),
         [this](const QVariant &) { setSubtitleDelay(0.0); }, whenMedia},
        {QStringLiteral("audio.delayStep"), QStringLiteral(QT_TR_NOOP("Audio delay")),
         [this](const QVariant &arg) { setAudioDelay(m_targetAudioDelay + arg.toDouble()); }, whenMedia},
        {QStringLiteral("audio.delayReset"), QStringLiteral(QT_TR_NOOP("Reset audio delay")),
         [this](const QVariant &) { setAudioDelay(0.0); }, whenMedia},
    };
    for (Action a : actions) {
        a.context = staticMetaObject.className(); // titles translate live
        if (auto r = registry.add(a); !r)
            return r;
    }
    return {};
}

void PlaybackActions::open(const QVariant &arg)
{
    const bool isMap = arg.metaType() == QMetaType::fromType<QVariantMap>();
    const QVariant location = isMap ? arg.toMap().value(QStringLiteral("location")) : arg;
    const bool paused = isMap && arg.toMap().value(QStringLiteral("paused")).toBool();
    const MediaSource source = sourceFrom(location);
    if (!source.isValid()) {
        m_osd->show(tr("Nothing to open"));
        return;
    }
    // Dropping or opening a subtitle file adds it to what is playing.
    if (source.isSubtitleFile()) {
        if (hasMedia())
            addSubtitle(location);
        else
            m_osd->show(tr("Open a video before its subtitles"));
        return;
    }
    // A delay fitted to one file is wrong for the next.
    m_targetSubtitleDelay = 0.0;
    m_backend->setSubtitleDelay(0.0);
    m_targetAudioDelay = 0.0;
    m_backend->setAudioDelay(0.0);
    // The engine keeps pause across files: say what this one wants.
    m_backend->setPaused(paused);
    m_backend->load(source).then(this, [this, source](const Result<void> &r) {
        if (!r && r.error().code != Error::Code::Cancelled)
            m_osd->show(tr("Cannot open %1: %2").arg(source.fileName(), r.error().message));
    });
}

void PlaybackActions::addSubtitle(const QVariant &location)
{
    const MediaSource source = sourceFrom(location);
    if (!source.isValid())
        return;
    m_backend->addSubtitle(source);
    m_osd->show(tr("Subtitles: %1").arg(source.fileName()));
}

void PlaybackActions::setVolume(double percent)
{
    m_targetVolume = std::clamp(percent, 0.0, IPlayerBackend::kMaxVolume);
    m_backend->setVolume(m_targetVolume);
    if (m_backend->state()->muted() && percent > 0)
        m_backend->setMuted(false);
    m_osd->show(tr("Volume %1%").arg(std::lround(m_targetVolume)));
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
    const QList<Track> tracks = tracksOfType(m_backend->state()->tracks(), TrackType::Audio);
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
    const QList<Track> tracks = tracksOfType(m_backend->state()->tracks(), TrackType::Subtitle);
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

void PlaybackActions::selectTrack(TrackType type, int id)
{
    if (id < 0) {
        if (type == TrackType::Subtitle) {
            m_backend->selectTrack(type, -1);
            m_osd->show(tr("Subtitles: off"));
        }
        return;
    }
    const QList<Track> tracks = tracksOfType(m_backend->state()->tracks(), type);
    const auto it = std::ranges::find(tracks, id, &Track::id);
    if (it == tracks.end())
        return;
    m_backend->selectTrack(type, id);
    m_osd->show((type == TrackType::Audio ? tr("Audio: %1") : tr("Subtitles: %1")).arg(describe(*it)));
}

void PlaybackActions::setSubtitleDelay(double seconds)
{
    // Round to milliseconds so 0.1 steps do not drift.
    const double delay = std::round(std::clamp(seconds, -kMaxSubtitleDelay, kMaxSubtitleDelay) * 1000.0) / 1000.0;
    m_targetSubtitleDelay = delay;
    m_backend->setSubtitleDelay(delay);
    m_osd->show(tr("Subtitle delay %1").arg(signedSeconds(delay)));
}

void PlaybackActions::setAudioDelay(double seconds)
{
    const double delay = std::round(std::clamp(seconds, -kMaxSubtitleDelay, kMaxSubtitleDelay) * 1000.0) / 1000.0;
    m_targetAudioDelay = delay;
    m_backend->setAudioDelay(delay);
    m_osd->show(tr("Audio delay %1").arg(signedSeconds(delay)));
}

bool PlaybackActions::hasMedia() const
{
    return m_backend->state()->hasMedia();
}

} // namespace ol
