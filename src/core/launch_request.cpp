// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "launch_request.h"

#include "action_registry.h"
#include "last_session.h"

namespace ol {

QVariantMap LaunchRequest::toMap() const
{
    return {
        {QStringLiteral("file"), file.toString()},
        {QStringLiteral("continue"), resume},
        {QStringLiteral("open"), askForFile},
    };
}

LaunchRequest LaunchRequest::fromMap(const QVariantMap &map)
{
    LaunchRequest out;
    if (const QString file = map.value(QStringLiteral("file")).toString(); !file.isEmpty())
        out.file = QUrl(file);
    out.resume = map.value(QStringLiteral("continue")).toBool();
    out.askForFile = map.value(QStringLiteral("open")).toBool();
    return out;
}

void carryOut(const LaunchRequest &request, ActionRegistry &actions, LastSession &lastSession)
{
    if (!request.file.isEmpty())
        actions.trigger(QStringLiteral("file.open"), request.file);
    else if (request.resume)
        lastSession.resume();
    else if (request.askForFile)
        actions.trigger(QStringLiteral("file.openDialog"));
}

} // namespace ol
