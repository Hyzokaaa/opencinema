// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "key_commands.h"

#include <QCoreApplication>

namespace ol {

namespace {

KeyCommand command(const char *group, const char *action, const char *title, QVariant arg = {})
{
    return {Binding{QString::fromLatin1(action), arg.isValid() ? QVariant(arg.toDouble()) : QVariant()},
            QString::fromLatin1(group), QString::fromUtf8(title)};
}

} // namespace

const QList<KeyCommandGroup> &keyCommandGroups()
{
    static const QList<KeyCommandGroup> groups{
        {QStringLiteral("playback"), QStringLiteral(QT_TRANSLATE_NOOP("KeyCommands", "Playback"))},
        {QStringLiteral("seek"), QStringLiteral(QT_TRANSLATE_NOOP("KeyCommands", "Moving through the video"))},
        {QStringLiteral("audio"), QStringLiteral(QT_TRANSLATE_NOOP("KeyCommands", "Audio"))},
        {QStringLiteral("subtitles"), QStringLiteral(QT_TRANSLATE_NOOP("KeyCommands", "Subtitles"))},
        {QStringLiteral("picture"), QStringLiteral(QT_TRANSLATE_NOOP("KeyCommands", "Picture"))},
        {QStringLiteral("window"), QStringLiteral(QT_TRANSLATE_NOOP("KeyCommands", "Window"))},
        {QStringLiteral("app"), QStringLiteral(QT_TRANSLATE_NOOP("KeyCommands", "Files and app"))},
    };
    return groups;
}

const QList<KeyCommand> &keyCommands()
{
    static const QList<KeyCommand> commands{
        command("playback", "playback.togglePause", QT_TRANSLATE_NOOP("KeyCommands", "Play or pause")),
        command("playback", "playback.activate", QT_TRANSLATE_NOOP("KeyCommands", "Play or pause, or open a file")),
        command("playback", "playback.stop", QT_TRANSLATE_NOOP("KeyCommands", "Stop")),
        command("playback", "playlist.previous", QT_TRANSLATE_NOOP("KeyCommands", "Previous file")),
        command("playback", "playlist.next", QT_TRANSLATE_NOOP("KeyCommands", "Next file")),
        command("playback", "playback.speedStep", QT_TRANSLATE_NOOP("KeyCommands", "Faster"), 0.1),
        command("playback", "playback.speedStep", QT_TRANSLATE_NOOP("KeyCommands", "Slower"), -0.1),
        command("playback", "playback.speedReset", QT_TRANSLATE_NOOP("KeyCommands", "Normal speed")),

        command("seek", "playback.seek", QT_TRANSLATE_NOOP("KeyCommands", "Forward 3 s"), 3),
        command("seek", "playback.seek", QT_TRANSLATE_NOOP("KeyCommands", "Back 3 s"), -3),
        command("seek", "playback.seek", QT_TRANSLATE_NOOP("KeyCommands", "Forward 5 s"), 5),
        command("seek", "playback.seek", QT_TRANSLATE_NOOP("KeyCommands", "Back 5 s"), -5),
        command("seek", "playback.seek", QT_TRANSLATE_NOOP("KeyCommands", "Forward 10 s"), 10),
        command("seek", "playback.seek", QT_TRANSLATE_NOOP("KeyCommands", "Back 10 s"), -10),
        command("seek", "playback.seek", QT_TRANSLATE_NOOP("KeyCommands", "Forward 30 s"), 30),
        command("seek", "playback.seek", QT_TRANSLATE_NOOP("KeyCommands", "Back 30 s"), -30),
        command("seek", "playback.seek", QT_TRANSLATE_NOOP("KeyCommands", "Forward 1 min"), 60),
        command("seek", "playback.seek", QT_TRANSLATE_NOOP("KeyCommands", "Back 1 min"), -60),
        command("seek", "playback.seekTo", QT_TRANSLATE_NOOP("KeyCommands", "Back to the start"), 0),

        command("audio", "audio.volumeStep", QT_TRANSLATE_NOOP("KeyCommands", "Volume up"), 5),
        command("audio", "audio.volumeStep", QT_TRANSLATE_NOOP("KeyCommands", "Volume down"), -5),
        command("audio", "audio.toggleMute", QT_TRANSLATE_NOOP("KeyCommands", "Mute")),
        command("audio", "tracks.cycleAudio", QT_TRANSLATE_NOOP("KeyCommands", "Next audio track")),
        command("audio", "audio.delayStep", QT_TRANSLATE_NOOP("KeyCommands", "Play the sound 0.1 s earlier"), -0.1),
        command("audio", "audio.delayStep", QT_TRANSLATE_NOOP("KeyCommands", "Play the sound 0.1 s later"), 0.1),
        command("audio", "audio.delayReset", QT_TRANSLATE_NOOP("KeyCommands", "Reset audio delay")),

        command("subtitles", "tracks.cycleSubtitle", QT_TRANSLATE_NOOP("KeyCommands", "Next subtitle track")),
        command("subtitles", "subtitles.delayStep", QT_TRANSLATE_NOOP("KeyCommands", "Show subtitles 0.1 s earlier"), -0.1),
        command("subtitles", "subtitles.delayStep", QT_TRANSLATE_NOOP("KeyCommands", "Show subtitles 0.1 s later"), 0.1),
        command("subtitles", "subtitles.delayReset", QT_TRANSLATE_NOOP("KeyCommands", "Reset subtitle delay")),
        command("subtitles", "subtitles.sizeStep", QT_TRANSLATE_NOOP("KeyCommands", "Bigger subtitles"), 10),
        command("subtitles", "subtitles.sizeStep", QT_TRANSLATE_NOOP("KeyCommands", "Smaller subtitles"), -10),
        command("subtitles", "subtitles.syncAudio", QT_TRANSLATE_NOOP("KeyCommands", "Sync subtitles with the audio")),
        command("subtitles", "view.toggleSubtitlePanel", QT_TRANSLATE_NOOP("KeyCommands", "Search subtitles online")),
        command("subtitles", "subtitles.loadDialog", QT_TRANSLATE_NOOP("KeyCommands", "Load subtitle file")),

        command("picture", "video.aspectCycle", QT_TRANSLATE_NOOP("KeyCommands", "Next aspect ratio")),
        command("picture", "video.zoomStep", QT_TRANSLATE_NOOP("KeyCommands", "Zoom in"), 1),
        command("picture", "video.zoomStep", QT_TRANSLATE_NOOP("KeyCommands", "Zoom out"), -1),
        command("picture", "video.fill", QT_TRANSLATE_NOOP("KeyCommands", "Fill the window")),
        command("picture", "video.rotate", QT_TRANSLATE_NOOP("KeyCommands", "Rotate 90°")),
        command("picture", "video.brightnessStep", QT_TRANSLATE_NOOP("KeyCommands", "Brighter"), 5),
        command("picture", "video.brightnessStep", QT_TRANSLATE_NOOP("KeyCommands", "Darker"), -5),
        command("picture", "video.contrastStep", QT_TRANSLATE_NOOP("KeyCommands", "More contrast"), 5),
        command("picture", "video.contrastStep", QT_TRANSLATE_NOOP("KeyCommands", "Less contrast"), -5),
        command("picture", "video.saturationStep", QT_TRANSLATE_NOOP("KeyCommands", "More colour"), 5),
        command("picture", "video.saturationStep", QT_TRANSLATE_NOOP("KeyCommands", "Less colour"), -5),
        command("picture", "video.resetPicture", QT_TRANSLATE_NOOP("KeyCommands", "Reset picture")),
        command("window", "view.toggleFullscreen", QT_TRANSLATE_NOOP("KeyCommands", "Fullscreen")),
        command("window", "view.escape", QT_TRANSLATE_NOOP("KeyCommands", "Leave fullscreen or minimize")),
        command("window", "view.togglePlaylist", QT_TRANSLATE_NOOP("KeyCommands", "Playlist")),
        command("window", "view.toggleStats", QT_TRANSLATE_NOOP("KeyCommands", "Statistics")),
        command("window", "view.minimize", QT_TRANSLATE_NOOP("KeyCommands", "Minimize")),
        command("window", "video.saveFrameDialog", QT_TRANSLATE_NOOP("KeyCommands", "Save frame as image")),

        command("app", "file.openDialog", QT_TRANSLATE_NOOP("KeyCommands", "Open file")),
        command("app", "app.settings", QT_TRANSLATE_NOOP("KeyCommands", "Options")),
        command("app", "updates.check", QT_TRANSLATE_NOOP("KeyCommands", "Check for updates")),
        command("app", "app.quit", QT_TRANSLATE_NOOP("KeyCommands", "Quit")),
    };
    return commands;
}

QString keyCommandText(const QString &source)
{
    return QCoreApplication::translate("KeyCommands", source.toUtf8().constData());
}

} // namespace ol
