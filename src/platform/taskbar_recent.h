// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "i_taskbar_recent.h"

#include <memory>

namespace ol {

// The ITaskbarRecent of this operating system: the jump list on Windows,
// the Dock's recent documents on macOS. Linux desktops have no list an
// application can fill: there it does nothing (the .desktop file offers
// fixed entries instead).
std::unique_ptr<ITaskbarRecent> createTaskbarRecent();

} // namespace ol
