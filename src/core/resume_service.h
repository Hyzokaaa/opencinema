// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "history_store.h"
#include "media_identifier.h"

#include <QObject>
#include <QTimer>

namespace ol {

class IPlayerBackend;
class Osd;
class SettingsStore;

// Remembers where each file was left (position, audio and subtitle track,
// subtitle delay) and restores it when the file is opened again, even
// renamed or moved: files are recognised by content (MediaKey).
//
// Saves every few seconds while playing, on pause, when the file changes
// and on destruction. Never saves before the restore decision for the
// current file is made, so an early save cannot overwrite the memory.
class ResumeService final : public QObject
{
    Q_OBJECT

public:
    static constexpr int kDefaultSaveIntervalMs = 5000;
    // Closer to the start than this is not worth resuming.
    static constexpr double kMinResumeSeconds = 10.0;
    // Closer to the end than this counts as watched: start over next time.
    static constexpr double kEndMarginSeconds = 20.0;

    ResumeService(IPlayerBackend *backend, HistoryStore *history, MediaIdentifier *identifier,
                  SettingsStore *settings, Osd *osd, int saveIntervalMs = kDefaultSaveIntervalMs,
                  QObject *parent = nullptr);
    ~ResumeService() override;

    // Writes the current file's memory now (if it is known yet).
    void saveNow();

Q_SIGNALS:
    // The memory of the current file was applied (or there was none).
    void ready();

private:
    void onFileLoaded();
    void apply(const PlaybackMemory &memory);
    void updateSnapshot();
    void forget();

    IPlayerBackend *m_backend;
    HistoryStore *m_history;
    MediaIdentifier *m_identifier;
    SettingsStore *m_settings;
    Osd *m_osd;
    QTimer m_saveTimer;

    // Bumped per file so late answers about a previous file are dropped.
    quint64 m_generation = 0;
    MediaKey m_key;     // valid once identified
    bool m_ready = false;
    PlaybackMemory m_snapshot; // last known state of the current file
};

} // namespace ol
