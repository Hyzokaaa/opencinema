// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "sleep_guard.h"

#include "player_state.h"

namespace ol {

SleepGuard::SleepGuard(const PlayerState *state, IPowerInhibitor *inhibitor, int releaseDelayMs, QObject *parent)
    : QObject(parent)
    , m_state(state)
    , m_inhibitor(inhibitor)
{
    m_release.setSingleShot(true);
    m_release.setInterval(releaseDelayMs);
    connect(&m_release, &QTimer::timeout, this, [this] { apply(wanted()); });
    connect(state, &PlayerState::hasMediaChanged, this, &SleepGuard::update);
    connect(state, &PlayerState::pausedChanged, this, &SleepGuard::update);
    connect(state, &PlayerState::videoInfoChanged, this, &SleepGuard::update);
    update();
}

SleepGuard::~SleepGuard()
{
    apply(Inhibition::None);
}

Inhibition SleepGuard::wanted() const
{
    if (!m_state->hasMedia() || m_state->paused())
        return Inhibition::None;
    return m_state->videoWidth() > 0 ? Inhibition::SleepAndScreen : Inhibition::Sleep;
}

void SleepGuard::update()
{
    const Inhibition want = wanted();
    if (want == m_current) {
        m_release.stop();
        return;
    }
    // Stronger (or as strong): at once. Weaker: after the grace period.
    if (static_cast<int>(want) > static_cast<int>(m_current)) {
        m_release.stop();
        apply(want);
    } else if (!m_release.isActive()) {
        m_release.start();
    }
}

void SleepGuard::apply(Inhibition inhibition)
{
    if (inhibition == m_current)
        return;
    m_current = inhibition;
    m_inhibitor->setInhibition(inhibition);
}

} // namespace ol
