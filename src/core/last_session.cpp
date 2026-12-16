// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "last_session.h"

#include "action_registry.h"
#include "history_store.h"
#include "settings_store.h"

#include <QVariantMap>

namespace ol {

LastSession::LastSession(HistoryStore *history, SettingsStore *settings, ActionRegistry *actions, QObject *parent)
    : QObject(parent)
    , m_history(history)
    , m_settings(settings)
    , m_actions(actions)
{
}

void LastSession::restore()
{
    if (!m_settings->boolValue(settings::kReopenLast)) {
        Q_EMIT finished(false);
        return;
    }
    openLast(true);
}

void LastSession::resume()
{
    openLast(false);
}

void LastSession::openLast(bool paused)
{
    m_history->lastOpened().then(this, [this, paused](const Result<std::optional<QString>> &last) {
        if (!last || !last->has_value()) {
            Q_EMIT finished(false);
            return;
        }
        m_actions->trigger(QStringLiteral("file.open"),
                           QVariantMap{{QStringLiteral("location"), **last}, {QStringLiteral("paused"), paused}});
        Q_EMIT finished(true);
    });
}

} // namespace ol
