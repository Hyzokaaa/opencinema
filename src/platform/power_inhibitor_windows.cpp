// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "power_inhibitor.h"

#include <windows.h>

namespace ol {

namespace {

// SetThreadExecutionState: a flag for the calling thread, held until it is
// cleared. The guard lives on the GUI thread, which outlives playback.
class WindowsPowerInhibitor final : public IPowerInhibitor
{
public:
    ~WindowsPowerInhibitor() override { SetThreadExecutionState(ES_CONTINUOUS); }

    void setInhibition(Inhibition inhibition) override
    {
        EXECUTION_STATE state = ES_CONTINUOUS;
        if (inhibition != Inhibition::None)
            state |= ES_SYSTEM_REQUIRED;
        if (inhibition == Inhibition::SleepAndScreen)
            state |= ES_DISPLAY_REQUIRED;
        SetThreadExecutionState(state);
    }
};

} // namespace

std::unique_ptr<IPowerInhibitor> createPowerInhibitor(const QString &)
{
    return std::make_unique<WindowsPowerInhibitor>();
}

} // namespace ol
