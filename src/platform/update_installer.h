// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "i_update_installer.h"

#include <memory>

namespace ol {

// The IUpdateInstaller of this system: on Windows, for copies installed with
// the setup program, it downloads and runs the new setup silently. Portable
// copies and the other systems cannot install (Linux updates through
// Flatpak).
std::unique_ptr<IUpdateInstaller> createUpdateInstaller();

} // namespace ol
