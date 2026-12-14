// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "actions_vm.h"

#include "action_registry.h"

namespace oc {

ActionsVm::ActionsVm(ActionRegistry *registry, QObject *parent)
    : QObject(parent)
    , m_registry(registry)
{
}

bool ActionsVm::trigger(const QString &id, const QVariant &arg)
{
    return m_registry->trigger(id, arg).has_value();
}

bool ActionsVm::isEnabled(const QString &id) const
{
    const auto info = m_registry->info(id);
    return info && info->enabled;
}

QString ActionsVm::title(const QString &id) const
{
    const auto info = m_registry->info(id);
    return info ? info->title : QString();
}

} // namespace oc
