// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "action_registry.h"

#include <QCoreApplication>

#include <algorithm>

namespace ol {

namespace {

QString titleOf(const Action &a)
{
    return a.context ? QCoreApplication::translate(a.context, a.title.toUtf8().constData()) : a.title;
}

} // namespace

Result<void> ActionRegistry::add(Action action)
{
    if (action.id.isEmpty())
        return fail(Error::Code::InvalidArgument, QStringLiteral("action without id"));
    if (!action.run)
        return fail(Error::Code::InvalidArgument, QStringLiteral("action %1 has no handler").arg(action.id));
    if (contains(action.id))
        return fail(Error::Code::InvalidArgument, QStringLiteral("action %1 already registered").arg(action.id));
    m_actions.append(std::move(action));
    return {};
}

Result<void> ActionRegistry::trigger(const QString &id, const QVariant &arg)
{
    const auto it = std::ranges::find(m_actions, id, &Action::id);
    if (it == m_actions.end())
        return fail(Error::Code::NotFound, QStringLiteral("unknown action %1").arg(id));
    if (it->enabled && !it->enabled())
        return fail(Error::Code::Unsupported, QStringLiteral("action %1 is disabled").arg(id));
    // Copy: the handler may register or trigger other actions.
    const auto run = it->run;
    run(arg);
    Q_EMIT triggered(id, arg);
    return {};
}

bool ActionRegistry::contains(const QString &id) const
{
    return std::ranges::find(m_actions, id, &Action::id) != m_actions.end();
}

std::optional<ActionInfo> ActionRegistry::info(const QString &id) const
{
    const auto it = std::ranges::find(m_actions, id, &Action::id);
    if (it == m_actions.end())
        return std::nullopt;
    return ActionInfo{it->id, titleOf(*it), !it->enabled || it->enabled()};
}

QList<ActionInfo> ActionRegistry::list() const
{
    QList<ActionInfo> out;
    out.reserve(m_actions.size());
    for (const Action &a : m_actions)
        out.append(ActionInfo{a.id, titleOf(a), !a.enabled || a.enabled()});
    return out;
}

} // namespace ol
