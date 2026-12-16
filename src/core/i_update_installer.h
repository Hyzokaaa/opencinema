// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "result.h"

#include <QFuture>
#include <QString>
#include <QUrl>

#include <functional>

namespace ol {

// Puts a newer version in place of this one, where the app was installed
// in a way that allows it (the Windows installer). Implemented in
// src/platform; elsewhere it cannot install and the user downloads by hand.
class IUpdateInstaller
{
public:
    virtual ~IUpdateInstaller() = default;

    // End of the name of the release file it installs
    // ("-windows-x64-setup.exe"); empty when it cannot install here.
    virtual QString packageSuffix() const = 0;

    // Downloads the package and the release's SHA256SUMS, checks the
    // package against it (checksumFor) and starts installing. `progress`
    // gets 0..1 while downloading. On success the installer is running and
    // the app should quit.
    virtual QFuture<Result<void>> install(const QUrl &package, const QUrl &checksums,
                                          std::function<void(double)> progress) = 0;
};

} // namespace ol
