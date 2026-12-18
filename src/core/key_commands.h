// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "keymap.h"

#include <QList>
#include <QString>

namespace ol {

// What can be given a key in Options › Keyboard: an action, with its
// argument when it has one ("seek" forward 10 s). Every binding of every
// preset is one of these.
struct KeyCommand
{
    Binding binding;
    QString group; // id from keyCommandGroups()
    QString title; // English source, context "KeyCommands"
};

struct KeyCommandGroup
{
    QString id;
    QString title; // English source, context "KeyCommands"
};

const QList<KeyCommandGroup> &keyCommandGroups();
const QList<KeyCommand> &keyCommands();
// Translated text of a title above.
QString keyCommandText(const QString &source);

} // namespace ol
