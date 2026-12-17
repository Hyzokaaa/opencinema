// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "fake_subtitle_engine.h"

#include <utility>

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

SubtitleResult fakeResult(const QString &id, const QString &provider, int score)
{
    SubtitleResult r;
    r.id = id;
    r.provider = provider;
    r.name = QStringLiteral("Release.%1").arg(id);
    r.language = QStringLiteral("spa");
    r.matchedBy = score == 100 ? QStringLiteral("hash") : QStringLiteral("release");
    r.format = QStringLiteral("srt");
    r.score = score;
    return r;
}

QFuture<Result<QString>> FakeSubtitleEngine::startSearch(const SearchRequest &request)
{
    m_lastRequest = request;
    if (!m_failStart.isEmpty())
        return ready<Result<QString>>(fail(Error::Code::Engine, std::exchange(m_failStart, {})));
    ++m_searches;
    if (!m_deferStart)
        return ready<Result<QString>>(lastSearchId());
    m_startPromise = std::make_shared<QPromise<Result<QString>>>();
    m_startPromise->start();
    return m_startPromise->future();
}

void FakeSubtitleEngine::finishStart(const Result<QString> &id)
{
    m_startPromise->addResult(id);
    m_startPromise->finish();
    m_startPromise.reset();
}

void FakeSubtitleEngine::emitStatus(const QString &provider, ProviderState state, int count, const QString &error)
{
    Q_EMIT providerStatusChanged(lastSearchId(), ProviderStatus{provider, state, count, error});
}

void FakeSubtitleEngine::emitResults(const QList<SubtitleResult> &results)
{
    Q_EMIT resultsFound(lastSearchId(), results);
}

void FakeSubtitleEngine::emitDone(bool cancelled, const QString &error)
{
    Q_EMIT searchFinished(lastSearchId(), cancelled, error);
}

QFuture<Result<DownloadedSubtitle>> FakeSubtitleEngine::download(const QString &resultId, const QString &directory,
                                                                const QString &)
{
    m_downloadId = resultId;
    m_downloadPromise = std::make_shared<QPromise<Result<DownloadedSubtitle>>>();
    m_downloadPromise->start();
    Q_UNUSED(directory);
    return m_downloadPromise->future();
}

void FakeSubtitleEngine::finishDownload(const Result<DownloadedSubtitle> &result)
{
    m_downloadPromise->addResult(result);
    m_downloadPromise->finish();
    m_downloadPromise.reset();
    m_downloadId.clear();
}

QFuture<Result<QString>> FakeSubtitleEngine::startSync(const QString &, const QString &, const QString &outputPath)
{
    m_syncOutput = outputPath;
    const QString id = QStringLiteral("y%1").arg(++m_syncs);
    if (std::exchange(m_syncEarly, false))
        finishSync(SyncOutcome::AlreadyInSync);
    return ready<Result<QString>>(id);
}

void FakeSubtitleEngine::finishSync(SyncOutcome outcome, const QString &error)
{
    Q_EMIT syncFinished(QStringLiteral("y%1").arg(m_syncs), outcome,
                        outcome == SyncOutcome::Synced ? m_syncOutput : QString(), error);
}

} // namespace ol
