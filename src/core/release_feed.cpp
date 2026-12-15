// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "i_release_feed.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>

namespace ol {

Result<QList<ReleaseInfo>> parseGitHubReleases(const QByteArray &json)
{
    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson(json, &error);
    if (error.error != QJsonParseError::NoError)
        return fail(Error::Code::InvalidArgument, QStringLiteral("release list: %1").arg(error.errorString()));
    if (!doc.isArray())
        return fail(Error::Code::InvalidArgument, QStringLiteral("release list: not a list"));
    QList<ReleaseInfo> releases;
    for (const QJsonValue &value : doc.array()) {
        const QJsonObject o = value.toObject();
        ReleaseInfo r{o.value(QLatin1String("tag_name")).toString(), o.value(QLatin1String("html_url")).toString(),
                      o.value(QLatin1String("prerelease")).toBool(), o.value(QLatin1String("draft")).toBool()};
        if (!r.tag.isEmpty())
            releases.append(r);
    }
    return releases;
}

} // namespace ol
