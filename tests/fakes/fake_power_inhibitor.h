// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "i_power_inhibitor.h"

#include <QList>

namespace ol {

// Records what was asked of the system, in order.
class FakePowerInhibitor final : public IPowerInhibitor
{
public:
    void setInhibition(Inhibition inhibition) override { calls.append(inhibition); }

    Inhibition current() const { return calls.isEmpty() ? Inhibition::None : calls.last(); }

    QList<Inhibition> calls;
};

} // namespace ol
