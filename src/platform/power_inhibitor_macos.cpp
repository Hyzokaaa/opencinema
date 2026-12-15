// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "power_inhibitor.h"

#include <IOKit/pwr_mgt/IOPMLib.h>

namespace ol {

namespace {

// A power assertion: no idle display sleep for video, no idle system sleep
// for audio. Released when no longer needed.
class MacPowerInhibitor final : public IPowerInhibitor
{
public:
    explicit MacPowerInhibitor(const QString &reason)
        : m_reason(reason)
    {
    }

    ~MacPowerInhibitor() override { release(); }

    void setInhibition(Inhibition inhibition) override
    {
        release();
        if (inhibition == Inhibition::None)
            return;
        const CFStringRef type = inhibition == Inhibition::SleepAndScreen ? kIOPMAssertionTypePreventUserIdleDisplaySleep
                                                                          : kIOPMAssertionTypePreventUserIdleSystemSleep;
        const CFStringRef reason = m_reason.toCFString();
        if (IOPMAssertionCreateWithName(type, kIOPMAssertionLevelOn, reason, &m_assertion) != kIOReturnSuccess)
            m_assertion = kIOPMNullAssertionID;
        CFRelease(reason);
    }

private:
    void release()
    {
        if (m_assertion != kIOPMNullAssertionID)
            IOPMAssertionRelease(m_assertion);
        m_assertion = kIOPMNullAssertionID;
    }

    QString m_reason;
    IOPMAssertionID m_assertion = kIOPMNullAssertionID;
};

} // namespace

std::unique_ptr<IPowerInhibitor> createPowerInhibitor(const QString &reason)
{
    return std::make_unique<MacPowerInhibitor>(reason);
}

} // namespace ol
