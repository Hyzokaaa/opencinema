// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QList>
#include <QString>
#include <QVariant>
#include <Qt>

#include <optional>

namespace ol {

// A user input, independent of any GUI toolkit event class. Modifiers never
// include Qt::KeypadModifier (macOS sets it on arrow keys).
struct InputChord
{
    enum class Kind { Key, WheelUp, WheelDown, DoubleClick, MiddleClick };

    Kind kind = Kind::Key;
    int key = 0; // Qt::Key, only for Kind::Key
    Qt::KeyboardModifiers modifiers = Qt::NoModifier;

    static InputChord keyPress(int key, Qt::KeyboardModifiers mods = Qt::NoModifier)
    {
        return {Kind::Key, key, mods};
    }
    static InputChord of(Kind kind, Qt::KeyboardModifiers mods = Qt::NoModifier) { return {kind, 0, mods}; }

    friend bool operator==(const InputChord &, const InputChord &) = default;
};

struct Binding
{
    QString actionId;
    QVariant arg;
};

// Maps input to actions. Only the "Default" preset for now; user edits and
// other presets (mpv, PotPlayer-like, VLC-like) come with the shortcut
// editor in phase 2.
class Keymap
{
public:
    static Keymap defaults();

    // Replaces any existing binding for the same chord.
    void bind(const InputChord &chord, Binding binding);
    void unbind(const InputChord &chord);
    std::optional<Binding> lookup(const InputChord &chord) const;
    // Bindings of an action in binding order, for showing shortcuts in menus.
    QList<std::pair<InputChord, Binding>> bindingsFor(const QString &actionId) const;

private:
    QList<std::pair<InputChord, Binding>> m_bindings;
};

} // namespace ol
