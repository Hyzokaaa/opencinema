// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "result.h"

#include <QByteArray>
#include <QFuture>
#include <QList>
#include <QString>

namespace ol {

// One published version of OpenLumière.
struct ReleaseInfo
{
    QString tag;     // "v0.1.0-beta.2"
    QString pageUrl; // where to read about it and download it
    bool prerelease = false;
    bool draft = false;
};

// The list of published versions. Implemented over the network in
// src/platform and by a fake in tests.
class IReleaseFeed
{
public:
    virtual ~IReleaseFeed() = default;

    // Newest first, as published. Never blocks.
    virtual QFuture<Result<QList<ReleaseInfo>>> fetch() = 0;
};

// Reads the answer of GitHub's "list releases" API.
Result<QList<ReleaseInfo>> parseGitHubReleases(const QByteArray &json);

} // namespace ol
