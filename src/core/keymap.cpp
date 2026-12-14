// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "keymap.h"

#include <algorithm>

namespace oc {

Keymap Keymap::defaults()
{
    using K = InputChord::Kind;
    const auto key = &InputChord::keyPress;

    Keymap m;
    m.bind(key(Qt::Key_Space, Qt::NoModifier), {QStringLiteral("playback.togglePause"), {}});
    m.bind(key(Qt::Key_Left, Qt::NoModifier), {QStringLiteral("playback.seek"), -5.0});
    m.bind(key(Qt::Key_Right, Qt::NoModifier), {QStringLiteral("playback.seek"), 5.0});
    m.bind(key(Qt::Key_Left, Qt::ShiftModifier), {QStringLiteral("playback.seek"), -60.0});
    m.bind(key(Qt::Key_Right, Qt::ShiftModifier), {QStringLiteral("playback.seek"), 60.0});
    m.bind(key(Qt::Key_Up, Qt::NoModifier), {QStringLiteral("audio.volumeStep"), 5.0});
    m.bind(key(Qt::Key_Down, Qt::NoModifier), {QStringLiteral("audio.volumeStep"), -5.0});
    m.bind(InputChord::of(K::WheelUp), {QStringLiteral("audio.volumeStep"), 5.0});
    m.bind(InputChord::of(K::WheelDown), {QStringLiteral("audio.volumeStep"), -5.0});
    m.bind(key(Qt::Key_M, Qt::NoModifier), {QStringLiteral("audio.toggleMute"), {}});
    m.bind(key(Qt::Key_BracketLeft, Qt::NoModifier), {QStringLiteral("playback.speedStep"), -0.1});
    m.bind(key(Qt::Key_BracketRight, Qt::NoModifier), {QStringLiteral("playback.speedStep"), 0.1});
    m.bind(key(Qt::Key_Backspace, Qt::NoModifier), {QStringLiteral("playback.speedReset"), {}});
    m.bind(key(Qt::Key_A, Qt::NoModifier), {QStringLiteral("tracks.cycleAudio"), {}});
    m.bind(key(Qt::Key_S, Qt::NoModifier), {QStringLiteral("tracks.cycleSubtitle"), {}});
    m.bind(key(Qt::Key_F, Qt::NoModifier), {QStringLiteral("view.toggleFullscreen"), {}});
    m.bind(key(Qt::Key_Return, Qt::NoModifier), {QStringLiteral("view.toggleFullscreen"), {}});
    m.bind(key(Qt::Key_Enter, Qt::NoModifier), {QStringLiteral("view.toggleFullscreen"), {}});
    m.bind(InputChord::of(K::DoubleClick), {QStringLiteral("view.toggleFullscreen"), {}});
    m.bind(key(Qt::Key_Escape, Qt::NoModifier), {QStringLiteral("view.exitFullscreen"), {}});
    m.bind(key(Qt::Key_I, Qt::NoModifier), {QStringLiteral("view.toggleStats"), {}});
    m.bind(key(Qt::Key_Q, Qt::NoModifier), {QStringLiteral("app.quit"), {}});
    return m;
}

void Keymap::bind(const InputChord &chord, Binding binding)
{
    unbind(chord);
    m_bindings.append({chord, std::move(binding)});
}

void Keymap::unbind(const InputChord &chord)
{
    m_bindings.removeIf([&](const auto &entry) { return entry.first == chord; });
}

std::optional<Binding> Keymap::lookup(const InputChord &chord) const
{
    const auto it = std::ranges::find(m_bindings, chord, &std::pair<InputChord, Binding>::first);
    if (it == m_bindings.end())
        return std::nullopt;
    return it->second;
}

QList<InputChord> Keymap::chordsFor(const QString &actionId) const
{
    QList<InputChord> out;
    for (const auto &[chord, binding] : m_bindings)
        if (binding.actionId == actionId)
            out.append(chord);
    return out;
}

} // namespace oc
