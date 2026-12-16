// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QUrl>
#include <QVariantMap>

namespace ol {

class ActionRegistry;
class LastSession;

// What one start of the app was asked to do: open a file, continue the last
// video, or ask for a file. With "Use a single window" a later start hands
// it to the window already open.
struct LaunchRequest
{
    QUrl file;
    bool resume = false;     // --continue
    bool askForFile = false; // --open

    bool isEmpty() const { return file.isEmpty() && !resume && !askForFile; }

    QVariantMap toMap() const;
    static LaunchRequest fromMap(const QVariantMap &map);

    friend bool operator==(const LaunchRequest &, const LaunchRequest &) = default;
};

// Does it in this window. An empty request does nothing (the window is only
// brought forward).
void carryOut(const LaunchRequest &request, ActionRegistry &actions, LastSession &lastSession);

} // namespace ol
