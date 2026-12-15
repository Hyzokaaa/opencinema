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
        return {tag, QStringLiteral("https://github.com/Hyzokaaa/openlumiere/releases/tag/") + tag, prerelease, false};
    }

    Result<QList<ReleaseInfo>> answer = QList<ReleaseInfo>{};
    int requests = 0;
};

} // namespace ol
