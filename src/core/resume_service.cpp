// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "resume_service.h"

#include "i_player_backend.h"
#include "osd.h"
#include "player_state.h"
#include "settings_store.h"

#include <QCoreApplication>
#include <QLoggingCategory>

#include <algorithm>
#include <cmath>

Q_LOGGING_CATEGORY(lcResume, "ol.resume")

namespace ol {

namespace {

QString clock(double seconds)
{
    const int s = int(std::max(0.0, seconds));
    return s >= 3600 ? QStringLiteral("%1:%2:%3").arg(s / 3600).arg(s % 3600 / 60, 2, 10, QLatin1Char('0')).arg(s % 60, 2, 10, QLatin1Char('0'))
                     : QStringLiteral("%1:%2").arg(s / 60).arg(s % 60, 2, 10, QLatin1Char('0'));
}

bool hasTrack(const PlayerState &state, TrackType type, int id)
{
    return std::ranges::any_of(state.tracks(), [&](const Track &t) { return t.type == type && t.id == id; });
}

} // namespace

ResumeService::ResumeService(IPlayerBackend *backend, HistoryStore *history, MediaIdentifier *identifier,
                             SettingsStore *settings, Osd *osd, int saveIntervalMs, QObject *parent)
    : QObject(parent)
    , m_backend(backend)
    , m_history(history)
    , m_identifier(identifier)
    , m_settings(settings)
    , m_osd(osd)
{
    m_saveTimer.setInterval(saveIntervalMs);
    connect(&m_saveTimer, &QTimer::timeout, this, &ResumeService::saveNow);

    PlayerState *state = backend->state();
    connect(backend, &IPlayerBackend::fileLoaded, this, &ResumeService::onFileLoaded);
    connect(backend, &IPlayerBackend::endOfFile, this, [this] {
        updateSnapshot();
        saveNow();
    });
    connect(state, &PlayerState::positionChanged, this, &ResumeService::updateSnapshot);
    connect(state, &PlayerState::tracksChanged, this, &ResumeService::updateSnapshot);
    connect(state, &PlayerState::subtitleDelayChanged, this, &ResumeService::updateSnapshot);
    connect(state, &PlayerState::pausedChanged, this, [this] {
        if (m_backend->state()->paused())
            saveNow();
    });
    // Stopped or failed: the snapshot still holds the file that just ended.
    connect(state, &PlayerState::hasMediaChanged, this, [this] {
        if (!m_backend->state()->hasMedia()) {
            saveNow();
            forget();
        }
    });
}

ResumeService::~ResumeService()
{
    saveNow();
}

void ResumeService::onFileLoaded()
{
    // A new file without a stop in between: keep what we knew of the old one.
    saveNow();
    forget();

    const quint64 generation = ++m_generation;
    const QString location = m_backend->state()->mediaLocation();
    // media-title often arrives after the file is loaded.
    QString title = m_backend->state()->mediaTitle();
    if (title.isEmpty())
        title = MediaSource{location}.fileName();
    m_identifier->identify(location).then(this, [this, generation, location, title](const Result<MediaKey> &key) {
        if (generation != m_generation)
            return;
        if (!key) {
            qCInfo(lcResume).noquote() << "not remembered:" << key.error().message;
            return;
        }
        m_key = *key;
        m_history->recordOpened(m_key, location, title);
        m_history->memory(m_key).then(this, [this, generation](const Result<std::optional<PlaybackMemory>> &memory) {
            if (generation != m_generation)
                return;
            if (!memory)
                qCWarning(lcResume).noquote() << memory.error().message;
            else if (memory->has_value() && m_settings->boolValue(settings::kResume))
                apply(**memory);
            m_ready = true;
            updateSnapshot();
            m_saveTimer.start();
            Q_EMIT ready();
        });
    });
}

void ResumeService::apply(const PlaybackMemory &memory)
{
    const PlayerState &state = *m_backend->state();
    if (memory.audioId > 0 && hasTrack(state, TrackType::Audio, memory.audioId))
        m_backend->selectTrack(TrackType::Audio, memory.audioId);
    if (memory.subtitleId < 0)
        m_backend->selectTrack(TrackType::Subtitle, -1);
    else if (!memory.subtitleFile.isEmpty())
        // An external file is not part of the video: load it again (adding
        // selects it). If it is gone, the file's own default stays.
        m_identifier->ifExists(memory.subtitleFile).then(this, [this, file = memory.subtitleFile](bool exists) {
            if (exists && m_backend->state()->hasMedia())
                m_backend->addSubtitle(MediaSource{file});
        });
    else if (memory.subtitleId > 0 && hasTrack(state, TrackType::Subtitle, memory.subtitleId))
        m_backend->selectTrack(TrackType::Subtitle, memory.subtitleId);
    if (memory.subtitleDelay != 0.0)
        m_backend->setSubtitleDelay(memory.subtitleDelay);

    const double duration = state.duration() > 0 ? state.duration() : memory.duration;
    if (memory.position >= kMinResumeSeconds && (duration <= 0 || memory.position < duration - kEndMarginSeconds)) {
        m_backend->seek(memory.position, SeekMode::Absolute);
        m_osd->show(tr("Resumed at %1").arg(clock(memory.position)));
    }
}

void ResumeService::updateSnapshot()
{
    const PlayerState &state = *m_backend->state();
    if (!m_ready || !state.hasMedia())
        return;
    m_snapshot.position = state.position();
    m_snapshot.duration = state.duration();
    m_snapshot.subtitleDelay = state.subtitleDelay();
    m_snapshot.audioId = 0;
    m_snapshot.subtitleId = -1;
    m_snapshot.subtitleFile.clear();
    for (const Track &t : state.tracks()) {
        if (!t.selected)
            continue;
        if (t.type == TrackType::Audio) {
            m_snapshot.audioId = t.id;
        } else if (t.type == TrackType::Subtitle) {
            m_snapshot.subtitleId = t.id;
            if (t.external)
                m_snapshot.subtitleFile = t.externalFile;
        }
    }
}

void ResumeService::saveNow()
{
    if (!m_ready || !m_key.isValid())
        return;
    PlaybackMemory memory = m_snapshot;
    // Watched to the end: next time, start over (keep tracks and delay).
    if (memory.duration > 0 && memory.position >= memory.duration - kEndMarginSeconds)
        memory.position = 0.0;
    memory.updatedAt = QDateTime::currentDateTimeUtc();
    m_history->saveMemory(m_key, memory);
}

void ResumeService::forget()
{
    m_saveTimer.stop();
    m_key = {};
    m_ready = false;
    m_snapshot = {};
}

} // namespace ol
