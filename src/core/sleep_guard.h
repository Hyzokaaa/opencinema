// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "i_power_inhibitor.h"

#include <QObject>
#include <QTimer>

namespace ol {

class PlayerState;

// Keeps the computer awake while something plays: a video keeps the screen
// on, audio only keeps the system from suspending. Paused, stopped or at the
// end of the file, the system is free again after a short grace period, so
// moving from one episode to the next does not drop and retake it.
class SleepGuard final : public QObject
{
    Q_OBJECT

public:
    static constexpr int kReleaseDelayMs = 3000;

    SleepGuard(const PlayerState *state, IPowerInhibitor *inhibitor, int releaseDelayMs = kReleaseDelayMs,
               QObject *parent = nullptr);
    ~SleepGuard() override;

    Inhibition current() const { return m_current; }

private:
    Inhibition wanted() const;
    void update();
    void apply(Inhibition inhibition);

    const PlayerState *m_state;
    IPowerInhibitor *m_inhibitor;
    Inhibition m_current = Inhibition::None;
    QTimer m_release;
};

} // namespace ol
