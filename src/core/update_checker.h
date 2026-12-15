// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "app_version.h"
#include "i_release_feed.h"
#include "result.h"

#include <QObject>
#include <QString>
#include <QTimer>

#include <optional>

namespace ol {

class ActionRegistry;
class IReleaseFeed;
class Osd;
class PlayerState;
class SettingsStore;

// Tells when a newer OpenLumière is out; it never downloads or installs
// anything. Checks a little after start and once a day while open, unless
// turned off in Options. Someone on a pre-release hears of pre-releases
// too; someone on a final release only of final releases.
//
// A new version is announced once per run with a small prompt, never over
// a playing video: it waits for a pause or the end. "Not now" leaves only
// the title bar button; a skipped version is not announced again, except
// when the user checks by hand.
class UpdateChecker final : public QObject
{
    Q_OBJECT

public:
    static constexpr int kStartDelayMs = 5000;
    static constexpr int kIntervalMs = 24 * 60 * 60 * 1000;

    // `state` may be null (then nothing counts as playing).
    UpdateChecker(IReleaseFeed *feed, SettingsStore *settings, Osd *osd, const PlayerState *state,
                  const QString &currentVersion, QObject *parent = nullptr);

    // Schedules the automatic checks (when the setting allows them).
    void start(int firstDelayMs = kStartDelayMs);

    // Empty when there is nothing newer.
    QString availableVersion() const { return m_available ? m_available->toString() : QString(); }
    QString releasePage() const { return m_page; }
    QString currentVersion() const { return m_current ? m_current->toString() : QString(); }
    // The announcement prompt is up.
    bool promptVisible() const;

    // "updates.check", "updates.show", "updates.open", "updates.dismiss"
    // and "updates.skip".
    Result<void> registerInto(ActionRegistry &registry);

    // The newest release worth announcing to someone on `current`.
    struct Pick
    {
        AppVersion version;
        QString page;
    };
    static std::optional<Pick> newest(const QList<ReleaseInfo> &releases, const AppVersion &current);

Q_SIGNALS:
    void changed();
    // The UI opens it in the browser.
    void openPageRequested(const QString &url);

private:
    void check(bool manual);
    void setAvailable(std::optional<AppVersion> version, const QString &page);
    bool enabled() const;
    void setPrompt(bool wanted, bool forced = false);

    IReleaseFeed *m_feed;
    SettingsStore *m_settings;
    Osd *m_osd;
    const PlayerState *m_state;
    std::optional<AppVersion> m_current;
    std::optional<AppVersion> m_available;
    QString m_page;
    QString m_announced; // shown on screen once per version and run
    bool m_checking = false;
    bool m_promptWanted = false;
    bool m_promptForced = false; // asked for: shows even over a playing video
    QTimer m_timer;
};

} // namespace ol
