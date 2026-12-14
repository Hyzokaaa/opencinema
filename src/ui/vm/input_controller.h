// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "keymap.h"

#include <QObject>

#include <optional>

class QEvent;

namespace oc {

class ActionRegistry;

// Window-level event filter: keyboard, wheel and double click → Keymap →
// ActionRegistry. One place for all input instead of scattered QML
// handlers, so every input can be rebound and works the same everywhere.
class InputController final : public QObject
{
    Q_OBJECT

public:
    InputController(const Keymap *keymap, ActionRegistry *actions, QObject *parent = nullptr);

    // Pure translation, exposed for tests.
    static std::optional<InputChord> chordFor(const QEvent *event);

    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    const Keymap *m_keymap;
    ActionRegistry *m_actions;
    int m_wheelAccumulator = 0;
};

} // namespace oc
