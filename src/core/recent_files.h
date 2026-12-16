// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "history_store.h"
#include "result.h"

#include <QList>
#include <QObject>

namespace ol {

class ActionRegistry;
class ITaskbarRecent;

// The files opened last, for "Open recent" in the menu and for the
// taskbar's right-click list. Follows the history as it changes.
class RecentFiles final : public QObject
{
    Q_OBJECT

public:
    static constexpr int kMenuCount = 8;
    static constexpr int kTaskbarCount = 4;

    // taskbar may be null (tests, systems without such a list).
    RecentFiles(HistoryStore *history, ITaskbarRecent *taskbar, QObject *parent = nullptr);

    const QList<RecentMedia> &items() const { return m_items; }

    // Reads the history again; changed() follows if anything differs.
    void refresh();

    // "history.clearRecent": forgets the list (each file still resumes
    // where it was left).
    Result<void> registerInto(ActionRegistry &registry);

Q_SIGNALS:
    void changed();

private:
    void setItems(const QList<RecentMedia> &items);

    HistoryStore *m_history;
    ITaskbarRecent *m_taskbar;
    QList<RecentMedia> m_items;
    bool m_loaded = false;
};

} // namespace ol
