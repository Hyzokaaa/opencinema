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
                      o.value(QLatin1String("prerelease")).toBool(), o.value(QLatin1String("draft")).toBool(), {}};
        for (const QJsonValue &asset : o.value(QLatin1String("assets")).toArray()) {
            const QJsonObject a = asset.toObject();
            ReleaseAsset entry{a.value(QLatin1String("name")).toString(),
                               a.value(QLatin1String("browser_download_url")).toString()};
            if (!entry.name.isEmpty() && !entry.url.isEmpty())
                r.assets.append(entry);
        }
        r.name = o.value(QLatin1String("name")).toString();
        if (!r.tag.isEmpty())
            releases.append(r);
    }
    return releases;
}

std::optional<QByteArray> checksumFor(const QByteArray &sums, const QString &fileName)
{
    for (const QByteArray &line : sums.split('\n')) {
        // "<64 hex>  <name>" (two spaces, or " *" for binary mode).
        const QByteArray trimmed = line.trimmed();
        const qsizetype space = trimmed.indexOf(' ');
        if (space != 64)
            continue;
        QByteArray name = trimmed.mid(space).trimmed();
        if (name.startsWith('*'))
            name.remove(0, 1);
        if (QString::fromUtf8(name) == fileName)
            return trimmed.left(64).toLower();
    }
    return std::nullopt;
}

} // namespace ol
