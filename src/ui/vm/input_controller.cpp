// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "input_controller.h"

#include "action_registry.h"

#include <QKeyEvent>
#include <QLoggingCategory>
#include <QMouseEvent>
#include <QWheelEvent>

Q_LOGGING_CATEGORY(lcInput, "oc.input")

namespace oc {

namespace {

// One notch of a classic mouse wheel; touchpads send smaller deltas.
constexpr int kWheelStep = 120;

Qt::KeyboardModifiers normalized(Qt::KeyboardModifiers mods)
{
    return mods & ~Qt::KeypadModifier;
}

} // namespace

InputController::InputController(const Keymap *keymap, ActionRegistry *actions, QObject *parent)
    : QObject(parent)
    , m_keymap(keymap)
    , m_actions(actions)
{
}

std::optional<InputChord> InputController::chordFor(const QEvent *event)
{
    switch (event->type()) {
    case QEvent::KeyPress: {
        const auto *e = static_cast<const QKeyEvent *>(event);
        return InputChord::keyPress(e->key(), normalized(e->modifiers()));
    }
    case QEvent::MouseButtonDblClick: {
        const auto *e = static_cast<const QMouseEvent *>(event);
        if (e->button() != Qt::LeftButton)
            return std::nullopt;
        return InputChord::of(InputChord::Kind::DoubleClick, normalized(e->modifiers()));
    }
    default:
        return std::nullopt;
    }
}

bool InputController::eventFilter(QObject *watched, QEvent *event)
{
    // TODO(E6): let text fields keep their keys (search panel).
    std::optional<InputChord> chord;
    if (event->type() == QEvent::Wheel) {
        const auto *e = static_cast<const QWheelEvent *>(event);
        if (m_wheelPassThrough && m_wheelPassThrough(e->position()))
            return QObject::eventFilter(watched, event);
        m_wheelAccumulator += e->angleDelta().y();
        if (std::abs(m_wheelAccumulator) < kWheelStep)
            return true;
        const auto kind = m_wheelAccumulator > 0 ? InputChord::Kind::WheelUp : InputChord::Kind::WheelDown;
        m_wheelAccumulator = 0;
        chord = InputChord::of(kind, normalized(e->modifiers()));
    } else {
        chord = chordFor(event);
    }

    if (!chord)
        return QObject::eventFilter(watched, event);
    const auto binding = m_keymap->lookup(*chord);
    if (!binding)
        return QObject::eventFilter(watched, event);

    if (auto r = m_actions->trigger(binding->actionId, binding->arg); !r && r.error().code != Error::Code::Unsupported)
        qCWarning(lcInput).noquote() << r.error().message;
    return true;
}

} // namespace oc
