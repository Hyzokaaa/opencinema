// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "i_update_installer.h"

#include <QStringList>

#include <functional>
#include <memory>

namespace ol {

// The IUpdateInstaller of this system. On Windows, a copy installed with the
// setup program downloads and runs the new setup silently; a copy from the
// zip unpacks the new zip beside itself and swaps folders once it quits
// (portable_update.ps1). On Linux, a Flatpak has the Flatpak portal install
// the new version from its repository and then opens it. macOS cannot
// install yet.
// `parentWindow` names the window the system's dialogs go over, in the
// portal's form ("x11:<id>"; empty when unknown).
std::unique_ptr<IUpdateInstaller> createUpdateInstaller(std::function<QString()> parentWindow = {});

#if defined(Q_OS_LINUX)
// The Flatpak one, opening `relaunch` (a command inside the app) once the
// update is in. For tests; the app uses createUpdateInstaller().
std::unique_ptr<IUpdateInstaller> createFlatpakUpdateInstaller(const QStringList &relaunch,
                                                               std::function<QString()> parentWindow = {});
#endif

} // namespace ol
