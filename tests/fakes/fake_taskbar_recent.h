// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "i_taskbar_recent.h"

namespace ol {

// Remembers every list it was given.
class FakeTaskbarRecent final : public ITaskbarRecent
{
public:
    void setRecent(const QList<RecentMedia> &items, const QString &heading) override
    {
        lists << items;
        this->heading = heading;
    }

    QList<QList<RecentMedia>> lists;
    QString heading;
};

} // namespace ol
