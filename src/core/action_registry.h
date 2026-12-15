// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "result.h"

#include <QList>
#include <QObject>
#include <QString>
#include <QVariant>

#include <functional>
#include <optional>

namespace ol {

// One thing the user can do. Menus, buttons, shortcuts, the command palette
// and scripts all go through the same Action by id.
struct Action
{
    QString id;     // "playback.togglePause"
    QString title;  // shown in menus and the palette (translatable)
    std::function<void(const QVariant &arg)> run;
    std::function<bool()> enabled; // empty: always enabled
    // With a context, title is an English source (QT_TR_NOOP) translated
    // each time it is read, so a language change shows at once.
    const char *context = nullptr;
};

struct ActionInfo
{
    QString id;
    QString title;
    bool enabled = true;
};

class ActionRegistry final : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;

    // Fails if the id is empty, already taken or has no handler.
    Result<void> add(Action action);

    // Runs the action. NotFound for unknown ids, Unsupported when disabled.
    Result<void> trigger(const QString &id, const QVariant &arg = {});

    bool contains(const QString &id) const;
    std::optional<ActionInfo> info(const QString &id) const;
    QList<ActionInfo> list() const;

Q_SIGNALS:
    void triggered(const QString &id, const QVariant &arg);

private:
    QList<Action> m_actions; // few dozen entries: linear lookup is fine
};

} // namespace ol
