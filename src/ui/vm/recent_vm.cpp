// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "recent_vm.h"

#include "recent_files.h"

#include <QFileInfo>
#include <QUrl>
#include <QVariantMap>

namespace ol {

RecentVm::RecentVm(const RecentFiles *recent, QObject *parent)
    : QObject(parent)
    , m_recent(recent)
{
    connect(recent, &RecentFiles::changed, this, &RecentVm::changed);
}

QVariantList RecentVm::items() const
{
    QVariantList out;
    for (const RecentMedia &item : m_recent->items()) {
        QString title = item.title;
        if (title.isEmpty()) {
            title = item.location.contains(QLatin1String("://")) ? QUrl(item.location).fileName()
                                                                 : QFileInfo(item.location).fileName();
            if (title.isEmpty())
                title = item.location;
        }
        out << QVariantMap{
            {QStringLiteral("title"), title},
            {QStringLiteral("location"), item.location},
            {QStringLiteral("position"), item.position},
            {QStringLiteral("duration"), item.duration},
        };
    }
    return out;
}

} // namespace ol
