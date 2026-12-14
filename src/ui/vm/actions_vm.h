// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QString>
#include <QVariant>
#include <QtQmlIntegration/qqmlintegration.h>

namespace oc {

class ActionRegistry;

// QML's door to ActionRegistry: buttons and menus trigger actions by id.
class ActionsVm : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Created by the application")

public:
    explicit ActionsVm(ActionRegistry *registry, QObject *parent = nullptr);

    // Returns false if the action is unknown or disabled.
    Q_INVOKABLE bool trigger(const QString &id, const QVariant &arg = {});
    Q_INVOKABLE bool isEnabled(const QString &id) const;
    Q_INVOKABLE QString title(const QString &id) const;

private:
    ActionRegistry *m_registry;
};

} // namespace oc
