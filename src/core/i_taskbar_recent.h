// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "history_store.h"

#include <QList>
#include <QString>

namespace ol {

// The recent files the system shows when the app's icon is right-clicked
// (Windows jump list, macOS Dock menu). Implemented in platform/ for each
// system; where the system has no such list it does nothing.
class ITaskbarRecent
{
public:
    virtual ~ITaskbarRecent() = default;

    // Replaces the list, newest first. `heading` names the group.
    virtual void setRecent(const QList<RecentMedia> &items, const QString &heading) = 0;
};

} // namespace ol
