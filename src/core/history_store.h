// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "media_identifier.h"
#include "result.h"

#include <QDateTime>
#include <QFuture>
#include <QObject>
#include <QString>
#include <QThreadPool>

#include <optional>

namespace ol {

// What is remembered about one media file to pick up where it was left.
struct PlaybackMemory
{
    double position = 0.0;     // seconds; 0 = start over
    double duration = 0.0;
    int audioId = 0;           // 0 = not recorded
    int subtitleId = 0;        // -1 = subtitles off, 0 = not recorded
    QString subtitleFile;      // the selected subtitle was this external file
    double subtitleDelay = 0.0;
    QDateTime updatedAt;

    friend bool operator==(const PlaybackMemory &, const PlaybackMemory &) = default;
};

// History and per-file playback memory in SQLite (WAL), on its own thread.
// All calls return at once; results arrive through futures, in call order.
// Schema changes are numbered migrations, applied when the store opens.
class HistoryStore final : public QObject
{
    Q_OBJECT

public:
    static constexpr int kSchemaVersion = 2;

    // path ":memory:" keeps everything in RAM (tests).
    explicit HistoryStore(QString path, QObject *parent = nullptr);
    // Finishes pending writes.
    ~HistoryStore() override;

    // Records that the file was opened (history) under its current path.
    QFuture<Result<void>> recordOpened(const MediaKey &key, const QString &location, const QString &title);
    QFuture<Result<void>> saveMemory(const MediaKey &key, const PlaybackMemory &memory);
    QFuture<Result<std::optional<PlaybackMemory>>> memory(const MediaKey &key);
    // Where the most recently opened file is now, if it still exists there.
    QFuture<Result<std::optional<QString>>> lastOpened();
    // Schema version actually in the database (tests, diagnostics).
    QFuture<Result<int>> schemaVersion();

private:
    template<typename T, typename F>
    QFuture<Result<T>> run(F &&work);

    QString m_path;
    QString m_connection;
    QThreadPool m_pool; // one long-lived thread owns the connection
};

} // namespace ol
