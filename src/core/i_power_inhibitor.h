// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

namespace ol {

// What the system must not do while something plays.
enum class Inhibition {
    None,
    Sleep,          // no suspend (audio: the screen may turn off)
    SleepAndScreen, // no suspend, no screen blanking or locking (video)
};

// Asks the operating system not to sleep or blank the screen. Implemented
// in platform/ for each system. Calls must not block: an implementation
// that talks to a service does it asynchronously.
class IPowerInhibitor
{
public:
    virtual ~IPowerInhibitor() = default;

    virtual void setInhibition(Inhibition inhibition) = 0;
};

} // namespace ol
