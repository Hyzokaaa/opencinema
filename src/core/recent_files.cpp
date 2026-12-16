// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "recent_files.h"

#include "action_registry.h"
#include "i_taskbar_recent.h"

#include <algorithm>

namespace ol {

RecentFiles::RecentFiles(HistoryStore *history, ITaskbarRecent *taskbar, QObject *parent)
    : QObject(parent)
    , m_history(history)
    , m_taskbar(taskbar)
{
    connect(m_history, &HistoryStore::historyChanged, this, &RecentFiles::refresh);
}

void RecentFiles::refresh()
{
    m_history->recent(kMenuCount).then(this, [this](const Result<QList<RecentMedia>> &items) {
        if (items)
            setItems(*items);
    });
}

void RecentFiles::setItems(const QList<RecentMedia> &items)
{
    const bool first = !m_loaded;
    m_loaded = true;
    if (items == m_items && !first)
        return;
    // The taskbar only cares about the first few and their names.
    const auto shelf = [](const QList<RecentMedia> &list) {
        QList<RecentMedia> out;
        for (const auto &item : list.first(std::min<qsizetype>(kTaskbarCount, list.size())))
            out << RecentMedia{item.location, item.title, 0.0, 0.0};
        return out;
    };
    const bool shelfChanged = first || shelf(items) != shelf(m_items);
    m_items = items;
    if (m_taskbar && shelfChanged)
        m_taskbar->setRecent(shelf(m_items), tr("Recent"));
    Q_EMIT changed();
}

Result<void> RecentFiles::registerInto(ActionRegistry &registry)
{
    return registry.add({QStringLiteral("history.clearRecent"), QStringLiteral(QT_TR_NOOP("Clear the list")),
                         [this](const QVariant &) { m_history->clearHistory(); },
                         [this] { return !m_items.isEmpty(); }, staticMetaObject.className()});
}

} // namespace ol
