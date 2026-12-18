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

    // Portable text, for files: "Ctrl+Shift+Left", "Space", "Alt+WheelUp".
    // Not for people: the UI shows the platform's own names.
    QString toString() const;
    static std::optional<InputChord> parse(QStringView text);

    friend bool operator==(const InputChord &, const InputChord &) = default;
};

struct Binding
{
    QString actionId;
    QVariant arg; // invalid, or a number (stored as double)

    friend bool operator==(const Binding &a, const Binding &b);
};

// Maps input to actions. Presets are built in; KeymapService puts the
// user's changes on top of one.
class Keymap
{
public:
    // OpenLumière's own preset.
    static Keymap defaults();
    // "openlumiere", "mpv", "vlc", "potplayer"; the first for anything else.
    static QStringList presetIds();
    static Keymap preset(const QString &id);

    // Replaces any existing binding for the same chord.
    void bind(const InputChord &chord, Binding binding);
    void unbind(const InputChord &chord);
    std::optional<Binding> lookup(const InputChord &chord) const;
    // Bindings of an action in binding order, for showing shortcuts in menus.
    QList<std::pair<InputChord, Binding>> bindingsFor(const QString &actionId) const;
    QList<std::pair<InputChord, Binding>> bindingsFor(const Binding &command) const;
    const QList<std::pair<InputChord, Binding>> &bindings() const { return m_bindings; }

private:
    QList<std::pair<InputChord, Binding>> m_bindings;
};

} // namespace ol
