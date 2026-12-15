// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QString>
#include <QVariant>
#include <QtQmlIntegration/qqmlintegration.h>

namespace ol {

class ActionRegistry;
class Keymap;

// QML's door to ActionRegistry: buttons and menus trigger actions by id.
class ActionsVm : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Created by the application")

    // Bumped when the interface language changes: bindings that call
    // title() or shortcut() depend on it to refresh.
    Q_PROPERTY(int language READ language NOTIFY languageChanged)

public:
    // keymap may be null (no shortcuts shown).
    ActionsVm(ActionRegistry *registry, const Keymap *keymap, QObject *parent = nullptr);

    // Returns false if the action is unknown or disabled.
    Q_INVOKABLE bool trigger(const QString &id, const QVariant &arg = {});
    Q_INVOKABLE bool isEnabled(const QString &id) const;
    Q_INVOKABLE QString title(const QString &id) const;
    // Keyboard shortcut for menus ("Ctrl+O"). arg narrows it to the binding
    // with that argument (seek +5 vs -5); empty if there is none.
    Q_INVOKABLE QString shortcut(const QString &id, const QVariant &arg = {}) const;

    int language() const { return m_language; }
    void notifyLanguageChanged()
    {
        ++m_language;
        Q_EMIT languageChanged();
    }

Q_SIGNALS:
    void languageChanged();

private:
    ActionRegistry *m_registry;
    const Keymap *m_keymap;
    int m_language = 0;
};

} // namespace ol
