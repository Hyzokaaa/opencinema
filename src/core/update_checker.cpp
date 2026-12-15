// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "update_checker.h"

#include "action_registry.h"
#include "i_release_feed.h"
#include "osd.h"
#include "player_state.h"
#include "settings_store.h"

#include <QFuture>
#include <QLoggingCategory>

Q_LOGGING_CATEGORY(lcUpdates, "ol.updates")

namespace ol {

namespace {

// Only pages of the project's own releases are ever opened.
const QString kPagePrefix = QStringLiteral("https://github.com/Hyzokaaa/openlumiere/releases/");

} // namespace

UpdateChecker::UpdateChecker(IReleaseFeed *feed, SettingsStore *settings, Osd *osd, const PlayerState *state,
                             const QString &currentVersion, QObject *parent)
    : QObject(parent)
    , m_feed(feed)
    , m_settings(settings)
    , m_osd(osd)
    , m_state(state)
    , m_current(AppVersion::parse(currentVersion))
{
    if (!m_current)
        qCWarning(lcUpdates).noquote() << "cannot read the version" << currentVersion << "- update checks are off";
    m_timer.setSingleShot(true);
    connect(&m_timer, &QTimer::timeout, this, [this] {
        m_timer.start(kIntervalMs);
        if (enabled())
            check(false);
    });
    connect(m_settings, &SettingsStore::changed, this, [this](const QString &key) {
        if (key == settings::kCheckUpdates && !enabled())
            setAvailable(std::nullopt, {});
        else if (key == settings::kCheckUpdates)
            check(false);
        else if (key == settings::kSkippedUpdate && m_available
                 && m_settings->stringValue(settings::kSkippedUpdate) == m_available->toString())
            setAvailable(std::nullopt, {});
    });
    // A waiting prompt shows once the video pauses or ends.
    if (m_state) {
        const auto refresh = [this] {
            if (m_promptWanted)
                Q_EMIT changed();
        };
        connect(m_state, &PlayerState::pausedChanged, this, refresh);
        connect(m_state, &PlayerState::hasMediaChanged, this, refresh);
    }
}

bool UpdateChecker::promptVisible() const
{
    const bool playing = m_state && m_state->hasMedia() && !m_state->paused();
    return m_available && m_promptWanted && (m_promptForced || !playing);
}

void UpdateChecker::setPrompt(bool wanted, bool forced)
{
    if (wanted == m_promptWanted && forced == m_promptForced)
        return;
    m_promptWanted = wanted;
    m_promptForced = wanted && forced;
    Q_EMIT changed();
}

bool UpdateChecker::enabled() const
{
    return m_current && m_settings->boolValue(settings::kCheckUpdates);
}

void UpdateChecker::start(int firstDelayMs)
{
    m_timer.start(firstDelayMs);
}

std::optional<UpdateChecker::Pick> UpdateChecker::newest(const QList<ReleaseInfo> &releases, const AppVersion &current)
{
    std::optional<Pick> best;
    for (const ReleaseInfo &r : releases) {
        if (r.draft || (r.prerelease && !current.isPrerelease()) || !r.pageUrl.startsWith(kPagePrefix))
            continue;
        const auto v = AppVersion::parse(r.tag);
        // A tag marked final but numbered as a pre-release counts as one.
        if (!v || (v->isPrerelease() && !current.isPrerelease()) || *v <= current)
            continue;
        if (!best || *v > best->version)
            best = Pick{*v, r.pageUrl};
    }
    return best;
}

void UpdateChecker::check(bool manual)
{
    if (!m_current || m_checking)
        return;
    m_checking = true;
    if (manual)
        m_osd->show(tr("Checking for updates…"));
    m_feed->fetch().then(this, [this, manual](const Result<QList<ReleaseInfo>> &releases) {
        m_checking = false;
        if (!releases) {
            qCInfo(lcUpdates).noquote() << "check failed:" << releases.error().message;
            if (manual)
                m_osd->show(tr("Could not check for updates"));
            return;
        }
        if (!manual && !enabled())
            return; // turned off while checking
        const auto pick = newest(*releases, *m_current);
        if (!pick) {
            qCInfo(lcUpdates) << "up to date";
            setAvailable(std::nullopt, {});
            if (manual)
                m_osd->show(tr("OpenLumière is up to date"));
            return;
        }
        const QString version = pick->version.toString();
        qCInfo(lcUpdates).noquote() << "available:" << version;
        if (!manual && m_settings->stringValue(settings::kSkippedUpdate) == version) {
            setAvailable(std::nullopt, {});
            return;
        }
        setAvailable(pick->version, pick->page);
        if (manual || m_announced != version) {
            m_announced = version;
            setPrompt(true, manual);
        }
    });
}

void UpdateChecker::setAvailable(std::optional<AppVersion> version, const QString &page)
{
    if (version == m_available && page == m_page)
        return;
    m_available = std::move(version);
    m_page = page;
    if (!m_available) {
        m_promptWanted = false;
        m_promptForced = false;
    }
    Q_EMIT changed();
}

Result<void> UpdateChecker::registerInto(ActionRegistry &registry)
{
    const char *context = staticMetaObject.className();
    for (auto r : {
             registry.add({QStringLiteral("updates.check"), QStringLiteral(QT_TR_NOOP("Check for updates")),
                           [this](const QVariant &) { check(true); }, [this] { return m_current.has_value(); },
                           context}),
             registry.add({QStringLiteral("updates.show"), QStringLiteral(QT_TR_NOOP("Show the new version")),
                           [this](const QVariant &) { setPrompt(true, true); },
                           [this] { return m_available.has_value(); }, context}),
             registry.add({QStringLiteral("updates.open"), QStringLiteral(QT_TR_NOOP("Download the new version")),
                           [this](const QVariant &) {
                               setPrompt(false);
                               Q_EMIT openPageRequested(m_page);
                           },
                           [this] { return m_available.has_value(); }, context}),
             registry.add({QStringLiteral("updates.dismiss"), QStringLiteral(QT_TR_NOOP("Not now")),
                           [this](const QVariant &) { setPrompt(false); }, [this] { return promptVisible(); },
                           context}),
             registry.add({QStringLiteral("updates.skip"), QStringLiteral(QT_TR_NOOP("Skip this version")),
                           [this](const QVariant &) {
                               if (m_available)
                                   (void)m_settings->set(settings::kSkippedUpdate, m_available->toString());
                           },
                           [this] { return m_available.has_value(); }, context}),
         }) {
        if (!r)
            return r;
    }
    return {};
}

} // namespace ol
