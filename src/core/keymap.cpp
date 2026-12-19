// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "keymap.h"

#include <QMetaEnum>

#include <algorithm>

namespace ol {

namespace {

using K = InputChord::Kind;

InputChord key(int k, Qt::KeyboardModifiers mods = Qt::NoModifier)
{
    return InputChord::keyPress(k, mods);
}

Binding to(const char *action, QVariant arg = {})
{
    return {QString::fromLatin1(action), arg.isValid() ? QVariant(arg.toDouble()) : QVariant()};
}

// What every preset has: OpenLumière's own windows and files.
void common(Keymap &m)
{
    m.bind(key(Qt::Key_O, Qt::ControlModifier), to("file.openDialog"));
    m.bind(key(Qt::Key_Comma, Qt::ControlModifier), to("app.settings"));
    m.bind(key(Qt::Key_Escape), to("view.escape"));
    m.bind(key(Qt::Key_Space), to("playback.togglePause"));
    m.bind(InputChord::of(K::DoubleClick), to("playback.activate"));
}

Keymap openLumiere()
{
    Keymap m;
    common(m);
    m.bind(key(Qt::Key_Left), to("playback.seek", -5));
    m.bind(key(Qt::Key_Right), to("playback.seek", 5));
    m.bind(key(Qt::Key_Left, Qt::ShiftModifier), to("playback.seek", -60));
    m.bind(key(Qt::Key_Right, Qt::ShiftModifier), to("playback.seek", 60));
    m.bind(key(Qt::Key_PageUp), to("playlist.previous"));
    m.bind(key(Qt::Key_PageDown), to("playlist.next"));
    m.bind(key(Qt::Key_Up), to("audio.volumeStep", 5));
    m.bind(key(Qt::Key_Down), to("audio.volumeStep", -5));
    m.bind(InputChord::of(K::WheelUp), to("audio.volumeStep", 5));
    m.bind(InputChord::of(K::WheelDown), to("audio.volumeStep", -5));
    m.bind(key(Qt::Key_M), to("audio.toggleMute"));
    m.bind(key(Qt::Key_BracketLeft), to("playback.speedStep", -0.1));
    m.bind(key(Qt::Key_BracketRight), to("playback.speedStep", 0.1));
    m.bind(key(Qt::Key_Backspace), to("playback.speedReset"));
    m.bind(key(Qt::Key_A), to("tracks.cycleAudio"));
    m.bind(key(Qt::Key_S), to("tracks.cycleSubtitle"));
    m.bind(key(Qt::Key_Z), to("subtitles.delayStep", -0.1));
    m.bind(key(Qt::Key_X), to("subtitles.delayStep", 0.1));
    m.bind(key(Qt::Key_Z, Qt::ShiftModifier), to("subtitles.delayReset"));
    m.bind(key(Qt::Key_S, Qt::ControlModifier), to("video.saveFrameDialog"));
    m.bind(key(Qt::Key_L), to("view.togglePlaylist"));
    m.bind(key(Qt::Key_F), to("view.toggleFullscreen"));
    m.bind(key(Qt::Key_Return), to("view.toggleFullscreen"));
    m.bind(key(Qt::Key_Enter), to("view.toggleFullscreen"));
    m.bind(InputChord::of(K::MiddleClick), to("view.toggleFullscreen"));
    m.bind(key(Qt::Key_I), to("view.toggleStats"));
    m.bind(key(Qt::Key_Q), to("app.quit"));
    return m;
}

// Close to mpv's own defaults, within what OpenLumière can do.
Keymap mpvLike()
{
    Keymap m;
    common(m);
    m.bind(key(Qt::Key_P), to("playback.togglePause"));
    m.bind(key(Qt::Key_Left), to("playback.seek", -5));
    m.bind(key(Qt::Key_Right), to("playback.seek", 5));
    m.bind(key(Qt::Key_Down), to("playback.seek", -60));
    m.bind(key(Qt::Key_Up), to("playback.seek", 60));
    m.bind(InputChord::of(K::WheelUp), to("playback.seek", 10));
    m.bind(InputChord::of(K::WheelDown), to("playback.seek", -10));
    m.bind(key(Qt::Key_9), to("audio.volumeStep", -5));
    m.bind(key(Qt::Key_0), to("audio.volumeStep", 5));
    m.bind(key(Qt::Key_M), to("audio.toggleMute"));
    m.bind(key(Qt::Key_BracketLeft), to("playback.speedStep", -0.1));
    m.bind(key(Qt::Key_BracketRight), to("playback.speedStep", 0.1));
    m.bind(key(Qt::Key_Backspace), to("playback.speedReset"));
    m.bind(key(Qt::Key_NumberSign), to("tracks.cycleAudio"));
    m.bind(key(Qt::Key_J), to("tracks.cycleSubtitle"));
    m.bind(key(Qt::Key_Z), to("subtitles.delayStep", -0.1));
    m.bind(key(Qt::Key_X), to("subtitles.delayStep", 0.1));
    m.bind(key(Qt::Key_Less), to("playlist.previous"));
    m.bind(key(Qt::Key_Greater), to("playlist.next"));
    m.bind(key(Qt::Key_Return), to("playlist.next"));
    m.bind(key(Qt::Key_S), to("video.saveFrameDialog"));
    m.bind(key(Qt::Key_F), to("view.toggleFullscreen"));
    m.bind(InputChord::of(K::DoubleClick), to("view.toggleFullscreen"));
    m.bind(key(Qt::Key_I), to("view.toggleStats"));
    m.bind(key(Qt::Key_Q), to("app.quit"));
    m.bind(key(Qt::Key_A, Qt::ShiftModifier), to("video.aspectCycle"));
    m.bind(key(Qt::Key_Plus, Qt::AltModifier), to("video.zoomStep", 1));
    m.bind(key(Qt::Key_Minus, Qt::AltModifier), to("video.zoomStep", -1));
    m.bind(key(Qt::Key_1), to("video.contrastStep", -5));
    m.bind(key(Qt::Key_2), to("video.contrastStep", 5));
    m.bind(key(Qt::Key_3), to("video.brightnessStep", -5));
    m.bind(key(Qt::Key_4), to("video.brightnessStep", 5));
    m.bind(key(Qt::Key_7), to("video.saturationStep", -5));
    m.bind(key(Qt::Key_8), to("video.saturationStep", 5));
    m.bind(key(Qt::Key_Plus, Qt::ControlModifier), to("audio.delayStep", 0.1));
    m.bind(key(Qt::Key_Minus, Qt::ControlModifier), to("audio.delayStep", -0.1));
    return m;
}

// Close to VLC's defaults.
Keymap vlcLike()
{
    Keymap m;
    common(m);
    m.bind(key(Qt::Key_Left), to("playback.seek", -10));
    m.bind(key(Qt::Key_Right), to("playback.seek", 10));
    m.bind(key(Qt::Key_Left, Qt::ShiftModifier), to("playback.seek", -3));
    m.bind(key(Qt::Key_Right, Qt::ShiftModifier), to("playback.seek", 3));
    m.bind(key(Qt::Key_Left, Qt::AltModifier), to("playback.seek", -10));
    m.bind(key(Qt::Key_Right, Qt::AltModifier), to("playback.seek", 10));
    m.bind(key(Qt::Key_Left, Qt::ControlModifier), to("playback.seek", -60));
    m.bind(key(Qt::Key_Right, Qt::ControlModifier), to("playback.seek", 60));
    m.bind(key(Qt::Key_Up, Qt::ControlModifier), to("audio.volumeStep", 5));
    m.bind(key(Qt::Key_Down, Qt::ControlModifier), to("audio.volumeStep", -5));
    m.bind(InputChord::of(K::WheelUp), to("audio.volumeStep", 5));
    m.bind(InputChord::of(K::WheelDown), to("audio.volumeStep", -5));
    m.bind(key(Qt::Key_M), to("audio.toggleMute"));
    m.bind(key(Qt::Key_N), to("playlist.next"));
    m.bind(key(Qt::Key_P), to("playlist.previous"));
    m.bind(key(Qt::Key_S), to("playback.stop"));
    m.bind(key(Qt::Key_Plus), to("playback.speedStep", 0.1));
    m.bind(key(Qt::Key_BracketRight), to("playback.speedStep", 0.1));
    m.bind(key(Qt::Key_Minus), to("playback.speedStep", -0.1));
    m.bind(key(Qt::Key_BracketLeft), to("playback.speedStep", -0.1));
    m.bind(key(Qt::Key_Equal), to("playback.speedReset"));
    m.bind(key(Qt::Key_B), to("tracks.cycleAudio"));
    m.bind(key(Qt::Key_V), to("tracks.cycleSubtitle"));
    m.bind(key(Qt::Key_G), to("subtitles.delayStep", -0.1));
    m.bind(key(Qt::Key_H), to("subtitles.delayStep", 0.1));
    m.bind(key(Qt::Key_S, Qt::ShiftModifier), to("video.saveFrameDialog"));
    m.bind(key(Qt::Key_F), to("view.toggleFullscreen"));
    m.bind(InputChord::of(K::DoubleClick), to("view.toggleFullscreen"));
    m.bind(key(Qt::Key_L, Qt::ControlModifier), to("view.togglePlaylist"));
    m.bind(key(Qt::Key_P, Qt::ControlModifier), to("app.settings"));
    m.bind(key(Qt::Key_I), to("view.toggleStats"));
    m.bind(key(Qt::Key_Q, Qt::ControlModifier), to("app.quit"));
    m.bind(key(Qt::Key_A), to("video.aspectCycle"));
    m.bind(key(Qt::Key_J), to("audio.delayStep", -0.1));
    m.bind(key(Qt::Key_K), to("audio.delayStep", 0.1));
    return m;
}

// Close to PotPlayer's defaults.
Keymap potPlayerLike()
{
    Keymap m;
    common(m);
    m.bind(key(Qt::Key_Left), to("playback.seek", -5));
    m.bind(key(Qt::Key_Right), to("playback.seek", 5));
    m.bind(key(Qt::Key_Left, Qt::ControlModifier), to("playback.seek", -30));
    m.bind(key(Qt::Key_Right, Qt::ControlModifier), to("playback.seek", 30));
    m.bind(key(Qt::Key_Up), to("audio.volumeStep", 5));
    m.bind(key(Qt::Key_Down), to("audio.volumeStep", -5));
    m.bind(InputChord::of(K::WheelUp), to("audio.volumeStep", 5));
    m.bind(InputChord::of(K::WheelDown), to("audio.volumeStep", -5));
    m.bind(key(Qt::Key_M), to("audio.toggleMute"));
    m.bind(key(Qt::Key_PageUp), to("playlist.previous"));
    m.bind(key(Qt::Key_PageDown), to("playlist.next"));
    m.bind(key(Qt::Key_F4), to("playback.stop"));
    m.bind(key(Qt::Key_C), to("playback.speedStep", 0.1));
    m.bind(key(Qt::Key_X), to("playback.speedStep", -0.1));
    m.bind(key(Qt::Key_Z), to("playback.speedReset"));
    m.bind(key(Qt::Key_Comma), to("subtitles.delayStep", -0.1));
    m.bind(key(Qt::Key_Period), to("subtitles.delayStep", 0.1));
    m.bind(key(Qt::Key_Slash), to("subtitles.delayReset"));
    m.bind(key(Qt::Key_E, Qt::ControlModifier), to("video.saveFrameDialog"));
    m.bind(key(Qt::Key_Return), to("view.toggleFullscreen"));
    m.bind(key(Qt::Key_Enter), to("view.toggleFullscreen"));
    m.bind(InputChord::of(K::DoubleClick), to("view.toggleFullscreen"));
    m.bind(key(Qt::Key_F6), to("view.togglePlaylist"));
    m.bind(key(Qt::Key_F5), to("app.settings"));
    m.bind(key(Qt::Key_Tab), to("view.toggleStats"));
    m.bind(key(Qt::Key_F4, Qt::AltModifier), to("app.quit"));
    return m;
}

const QList<std::pair<Qt::KeyboardModifier, QLatin1StringView>> &modifierNames()
{
    static const QList<std::pair<Qt::KeyboardModifier, QLatin1StringView>> names{
        {Qt::ControlModifier, QLatin1StringView("Ctrl")},
        {Qt::AltModifier, QLatin1StringView("Alt")},
        {Qt::ShiftModifier, QLatin1StringView("Shift")},
        {Qt::MetaModifier, QLatin1StringView("Meta")},
    };
    return names;
}

const QList<std::pair<InputChord::Kind, QLatin1StringView>> &mouseNames()
{
    static const QList<std::pair<InputChord::Kind, QLatin1StringView>> names{
        {K::WheelUp, QLatin1StringView("WheelUp")},
        {K::WheelDown, QLatin1StringView("WheelDown")},
        {K::DoubleClick, QLatin1StringView("DoubleClick")},
        {K::MiddleClick, QLatin1StringView("MiddleClick")},
    };
    return names;
}

} // namespace

bool operator==(const Binding &a, const Binding &b)
{
    if (a.actionId != b.actionId || a.arg.isValid() != b.arg.isValid())
        return false;
    return !a.arg.isValid() || qFuzzyCompare(1.0 + a.arg.toDouble(), 1.0 + b.arg.toDouble());
}

QString InputChord::toString() const
{
    QString text;
    for (const auto &[mod, name] : modifierNames())
        if (modifiers & mod)
            text += name + QLatin1Char('+');
    if (kind != Kind::Key) {
        for (const auto &[k, name] : mouseNames())
            if (k == kind)
                return text + name;
        return {};
    }
    const char *name = QMetaEnum::fromType<Qt::Key>().valueToKey(key);
    if (!name || qstrncmp(name, "Key_", 4) != 0)
        return {};
    return text + QLatin1StringView(name + 4);
}

std::optional<InputChord> InputChord::parse(QStringView text)
{
    const QList<QStringView> parts = text.trimmed().split(QLatin1Char('+'));
    if (parts.isEmpty() || parts.last().isEmpty())
        return std::nullopt;
    InputChord chord;
    for (qsizetype i = 0; i + 1 < parts.size(); ++i) {
        const auto it = std::ranges::find_if(modifierNames(), [&](const auto &m) { return parts[i] == m.second; });
        if (it == modifierNames().end())
            return std::nullopt;
        chord.modifiers |= it->first;
    }
    const QStringView last = parts.last();
    for (const auto &[k, name] : mouseNames()) {
        if (last == name) {
            chord.kind = k;
            return chord;
        }
    }
    bool ok = false;
    const int k = QMetaEnum::fromType<Qt::Key>().keyToValue(("Key_" + last.toLatin1()).constData(), &ok);
    if (!ok)
        return std::nullopt;
    chord.key = k;
    return chord;
}

Keymap Keymap::defaults()
{
    return openLumiere();
}

QStringList Keymap::presetIds()
{
    return {QStringLiteral("openlumiere"), QStringLiteral("mpv"), QStringLiteral("vlc"), QStringLiteral("potplayer")};
}

Keymap Keymap::preset(const QString &id)
{
    if (id == QLatin1String("mpv"))
        return mpvLike();
    if (id == QLatin1String("vlc"))
        return vlcLike();
    if (id == QLatin1String("potplayer"))
        return potPlayerLike();
    return openLumiere();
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

QList<std::pair<InputChord, Binding>> Keymap::bindingsFor(const Binding &command) const
{
    QList<std::pair<InputChord, Binding>> out;
    for (const auto &entry : m_bindings)
        if (entry.second == command)
            out.append(entry);
    return out;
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
