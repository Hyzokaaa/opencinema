// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "i_release_feed.h"

#include <QFuture>

namespace ol {

// Answers with whatever the test put in `answer`, and counts the requests.
class FakeReleaseFeed final : public IReleaseFeed
{
public:
    QFuture<Result<QList<ReleaseInfo>>> fetch() override
    {
        ++requests;
        return QtFuture::makeReadyValueFuture(answer);
    }

    static ReleaseInfo release(const QString &tag, bool prerelease = false)
    {
        return {tag, QStringLiteral("https://github.com/Hyzokaaa/openlumiere/releases/tag/") + tag, prerelease, false, {}};
    }

    // With the files a real release has.
    static ReleaseInfo withFiles(const QString &tag, bool prerelease = false)
    {
        ReleaseInfo r = release(tag, prerelease);
        const QString base = QStringLiteral("https://github.com/Hyzokaaa/openlumiere/releases/download/") + tag + u'/';
        const QString version = tag.mid(1);
        for (const QString &name : {QStringLiteral("OpenLumiere-%1-windows-x64-setup.exe").arg(version),
                                    QStringLiteral("OpenLumiere-%1-windows-x64.zip").arg(version),
                                    QStringLiteral("SHA256SUMS")})
            r.assets.append({name, base + name});
        return r;
    }

    // The newest build of main, as CI publishes it.
    static ReleaseInfo experimental(const QString &version)
    {
        ReleaseInfo r = withFiles(QStringLiteral("experimental"), true);
        r.name = QStringLiteral("OpenLumière ") + version;
        return r;
    }

    Result<QList<ReleaseInfo>> answer = QList<ReleaseInfo>{};
    int requests = 0;
};

} // namespace ol
