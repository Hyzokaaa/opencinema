// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "taskbar_recent.h"

namespace ol {

namespace {

// GNOME, KDE and the others build the icon's menu from the .desktop file
// alone; "Continue watching" and "Open a video" are declared there.
class NoTaskbarRecent final : public ITaskbarRecent
{
public:
    void setRecent(const QList<RecentMedia> &, const QString &) override {}
};

} // namespace

std::unique_ptr<ITaskbarRecent> createTaskbarRecent()
{
    return std::make_unique<NoTaskbarRecent>();
}

} // namespace ol
