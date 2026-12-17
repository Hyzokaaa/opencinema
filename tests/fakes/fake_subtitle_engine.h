// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "i_subtitle_engine.h"

#include <QHash>
#include <QPromise>

#include <memory>

namespace ol {

// In-memory ISubtitleEngine. Nothing happens by itself: tests drive the
// search with the emit* helpers and settle downloads and syncs by hand.
class FakeSubtitleEngine final : public ISubtitleEngine
{
    Q_OBJECT

public:
    using ISubtitleEngine::ISubtitleEngine;

    bool isAvailable() const override { return m_available; }
    bool canSync() const override { return m_canSync; }
    QFuture<Result<QString>> startSearch(const SearchRequest &request) override;
    void cancelSearch(const QString &searchId) override { m_cancelled.append(searchId); }
    QFuture<Result<DownloadedSubtitle>> download(const QString &resultId, const QString &directory,
                                                 const QString &videoPath) override;
    QFuture<Result<QString>> startSync(const QString &videoPath, const QString &subtitlePath,
                                       const QString &outputPath) override;

    // Test controls.
    void setAvailable(bool available)
    {
        m_available = available;
        Q_EMIT availabilityChanged();
    }
    void setCanSync(bool canSync) { m_canSync = canSync; }
    // Answer startSearch later (finishStart) instead of at once.
    void setDeferStart(bool defer) { m_deferStart = defer; }
    void finishStart(const Result<QString> &id);
    void failNextStart(const QString &message) { m_failStart = message; }

    QString lastSearchId() const { return QStringLiteral("s%1").arg(m_searches); }
    const SearchRequest &lastRequest() const { return m_lastRequest; }
    const QStringList &cancelled() const { return m_cancelled; }
    void emitStatus(const QString &provider, ProviderState state, int count = 0, const QString &error = {});
    void emitResults(const QList<SubtitleResult> &results);
    void emitDone(bool cancelled = false, const QString &error = {});

    // Downloads stay pending until finishDownload.
    QString pendingDownload() const { return m_downloadId; }
    void finishDownload(const Result<DownloadedSubtitle> &result);

    // The next sync finishes before its id is handed out.
    void finishNextSyncEarly() { m_syncEarly = true; }
    QString lastSyncOutput() const { return m_syncOutput; }
    void finishSync(SyncOutcome outcome, const QString &error = {});

private:
    bool m_available = true;
    bool m_canSync = true;
    bool m_deferStart = false;
    QString m_failStart;
    int m_searches = 0;
    int m_syncs = 0;
    bool m_syncEarly = false;
    SearchRequest m_lastRequest;
    QStringList m_cancelled;
    std::shared_ptr<QPromise<Result<QString>>> m_startPromise;
    QString m_downloadId;
    std::shared_ptr<QPromise<Result<DownloadedSubtitle>>> m_downloadPromise;
    QString m_syncOutput;
};

SubtitleResult fakeResult(const QString &id, const QString &provider, int score);

} // namespace ol
