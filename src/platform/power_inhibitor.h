// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "i_power_inhibitor.h"

#include <QString>

#include <memory>

namespace oc {

// The IPowerInhibitor of this operating system. `reason` is shown by
// systems that list who keeps them awake.
std::unique_ptr<IPowerInhibitor> createPowerInhibitor(const QString &reason);

} // namespace oc
