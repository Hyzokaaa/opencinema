// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "keymap.h"

#include <algorithm>

namespace ol {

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
    m.bind(key(Qt::Key_PageUp, Qt::NoModifier), {QStringLiteral("playlist.previous"), {}});
    m.bind(key(Qt::Key_PageDown, Qt::NoModifier), {QStringLiteral("playlist.next"), {}});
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
    m.bind(key(Qt::Key_Z, Qt::NoModifier), {QStringLiteral("subtitles.delayStep"), -0.1});
    m.bind(key(Qt::Key_X, Qt::NoModifier), {QStringLiteral("subtitles.delayStep"), 0.1});
    m.bind(key(Qt::Key_Z, Qt::ShiftModifier), {QStringLiteral("subtitles.delayReset"), {}});
    m.bind(key(Qt::Key_O, Qt::ControlModifier), {QStringLiteral("file.openDialog"), {}});
    m.bind(key(Qt::Key_S, Qt::ControlModifier), {QStringLiteral("video.saveFrameDialog"), {}});
    m.bind(key(Qt::Key_Comma, Qt::ControlModifier), {QStringLiteral("app.settings"), {}});
    m.bind(key(Qt::Key_L, Qt::NoModifier), {QStringLiteral("view.togglePlaylist"), {}});
    m.bind(key(Qt::Key_F, Qt::NoModifier), {QStringLiteral("view.toggleFullscreen"), {}});
    m.bind(key(Qt::Key_Return, Qt::NoModifier), {QStringLiteral("view.toggleFullscreen"), {}});
    m.bind(key(Qt::Key_Enter, Qt::NoModifier), {QStringLiteral("view.toggleFullscreen"), {}});
    m.bind(InputChord::of(K::DoubleClick), {QStringLiteral("playback.activate"), {}});
    m.bind(InputChord::of(K::MiddleClick), {QStringLiteral("view.toggleFullscreen"), {}});
    m.bind(key(Qt::Key_Escape, Qt::NoModifier), {QStringLiteral("view.escape"), {}});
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

QList<std::pair<InputChord, Binding>> Keymap::bindingsFor(const QString &actionId) const
{
    QList<std::pair<InputChord, Binding>> out;
    for (const auto &entry : m_bindings)
        if (entry.second.actionId == actionId)
            out.append(entry);
    return out;
}

} // namespace ol
