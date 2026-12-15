// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "actions_vm.h"

#include "action_registry.h"
#include "keymap.h"

#include <QKeySequence>

namespace ol {

ActionsVm::ActionsVm(ActionRegistry *registry, const Keymap *keymap, QObject *parent)
    : QObject(parent)
    , m_registry(registry)
    , m_keymap(keymap)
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

QString ActionsVm::shortcut(const QString &id, const QVariant &arg) const
{
    if (!m_keymap)
        return {};
    for (const auto &[chord, binding] : m_keymap->bindingsFor(id)) {
        if (chord.kind != InputChord::Kind::Key)
            continue;
        if (arg.isValid() && binding.arg != arg)
            continue;
        return QKeySequence(QKeyCombination(chord.modifiers, Qt::Key(chord.key))).toString(QKeySequence::NativeText);
    }
    return {};
}

} // namespace ol
