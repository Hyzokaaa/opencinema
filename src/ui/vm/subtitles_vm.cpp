// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "subtitles_vm.h"

#include "subtitle_service.h"

namespace ol {

namespace {

QString stateName(ProviderState state)
{
    switch (state) {
    case ProviderState::Searching:
        return QStringLiteral("searching");
    case ProviderState::Done:
        return QStringLiteral("done");
    case ProviderState::Failed:
        return QStringLiteral("failed");
    case ProviderState::Timeout:
        return QStringLiteral("timeout");
    case ProviderState::Cancelled:
        return QStringLiteral("cancelled");
    }
    return {};
}

} // namespace

SubtitlesVm::SubtitlesVm(SubtitleService *service, QObject *parent)
    : QObject(parent)
    , m_service(service)
{
    connect(service, &SubtitleService::changed, this, &SubtitlesVm::changed);
}

bool SubtitlesVm::available() const
{
    return m_service->isAvailable();
}

QString SubtitlesVm::phase() const
{
    switch (m_service->phase()) {
    case SubtitleService::Phase::Idle:
        return QStringLiteral("idle");
    case SubtitleService::Phase::Searching:
        return QStringLiteral("searching");
    case SubtitleService::Phase::Finished:
        return QStringLiteral("finished");
    case SubtitleService::Phase::Failed:
        return QStringLiteral("failed");
    }
    return {};
}

QString SubtitlesVm::error() const
{
    return m_service->error();
}

QVariantList SubtitlesVm::providers() const
{
    QVariantList out;
    for (const ProviderStatus &p : m_service->providers())
        out.append(QVariantMap{{QStringLiteral("name"), p.provider},
                               {QStringLiteral("state"), stateName(p.state)},
                               {QStringLiteral("count"), p.count},
                               {QStringLiteral("error"), p.error}});
    return out;
}

QVariantList SubtitlesVm::results() const
{
    QVariantList out;
    const QString busy = m_service->busyResultId();
    const QString loaded = m_service->loadedResultId();
    for (const SubtitleResult &r : m_service->results())
        out.append(QVariantMap{{QStringLiteral("id"), r.id},
                               {QStringLiteral("provider"), r.provider},
                               {QStringLiteral("name"), r.name},
                               {QStringLiteral("language"), r.language},
                               {QStringLiteral("matchedBy"), r.matchedBy},
                               {QStringLiteral("score"), r.score},
                               {QStringLiteral("hearingImpaired"), r.hearingImpaired},
                               {QStringLiteral("busy"), r.id == busy},
                               {QStringLiteral("loaded"), r.id == loaded}});
    return out;
}

bool SubtitlesVm::busy() const
{
    return !m_service->busyResultId().isEmpty();
}

bool SubtitlesVm::canSync() const
{
    return m_service->canSyncLoaded();
}

bool SubtitlesVm::syncing() const
{
    return m_service->syncing();
}

} // namespace ol
