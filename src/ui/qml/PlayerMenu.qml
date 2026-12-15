// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls.Basic
import OpenLumiere.Vm
import "Format.js" as Format

// Right-click menu. Every entry is an action from ActionRegistry.
StyledMenu {
    id: root

    required property PlayerVm player
    required property ShellVm shell

    ActionMenuItem { actionId: "file.openDialog" }

    MenuLine {}

    StyledMenu {
        title: qsTr("Playback")
        actions: root.actions

        ActionMenuItem {
            actionId: "playback.togglePause"
            label: root.player.paused ? qsTr("Play") : qsTr("Pause")
        }
        ActionMenuItem { actionId: "playback.stop" }
        ActionMenuItem { actionId: "playlist.previous" }
        ActionMenuItem { actionId: "playlist.next" }
        MenuLine {}
        ActionMenuItem { actionId: "playback.seek"; arg: 5.0; label: qsTr("Forward 5 s") }
        ActionMenuItem { actionId: "playback.seek"; arg: -5.0; label: qsTr("Back 5 s") }
        MenuLine {}
        ActionMenuItem { actionId: "playback.speedStep"; arg: 0.1; label: qsTr("Faster") }
        ActionMenuItem { actionId: "playback.speedStep"; arg: -0.1; label: qsTr("Slower") }
        ActionMenuItem { actionId: "playback.speedReset" }
    }

    StyledMenu {
        id: audioMenu
        title: qsTr("Audio")
        actions: root.actions

        Instantiator {
            model: root.player.audioTracks
            delegate: ActionMenuItem {
                required property var modelData
                actions: root.actions
                actionId: "tracks.selectAudio"
                arg: modelData.id
                label: modelData.label
                shortcutText: modelData.codec.toUpperCase()
                markable: true
                marked: modelData.selected
            }
            onObjectAdded: (index, object) => audioMenu.insertItem(index, object)
            onObjectRemoved: (index, object) => audioMenu.removeItem(object)
        }
        MenuLine {}
        ActionMenuItem { actionId: "audio.volumeStep"; arg: 5.0; label: qsTr("Volume up") }
        ActionMenuItem { actionId: "audio.volumeStep"; arg: -5.0; label: qsTr("Volume down") }
        ActionMenuItem {
            actionId: "audio.toggleMute"
            markable: true
            marked: root.player.muted
        }
    }

    StyledMenu {
        id: subtitleMenu
        title: qsTr("Subtitles")
        actions: root.actions
        implicitWidth: 260

        ActionMenuItem {
            actionId: "tracks.selectSubtitle"
            arg: -1
            label: qsTr("Off")
            markable: true
            marked: !root.player.subtitleSelected
        }
        Instantiator {
            model: root.player.subtitleTracks
            delegate: ActionMenuItem {
                required property var modelData
                actions: root.actions
                actionId: "tracks.selectSubtitle"
                arg: modelData.id
                label: modelData.label
                shortcutText: modelData.external ? qsTr("file") : modelData.codec.toUpperCase()
                markable: true
                marked: modelData.selected
            }
            onObjectAdded: (index, object) => subtitleMenu.insertItem(index + 1, object)
            onObjectRemoved: (index, object) => subtitleMenu.removeItem(object)
        }
        MenuLine {}
        ActionMenuItem {
            label: qsTr("Delay")
            shortcutText: Format.delay(root.player.subtitleDelay, Qt.locale())
            enabled: false
        }
        ActionMenuItem { actionId: "subtitles.delayStep"; arg: -0.1; label: qsTr("Show 0.1 s earlier") }
        ActionMenuItem { actionId: "subtitles.delayStep"; arg: 0.1; label: qsTr("Show 0.1 s later") }
        ActionMenuItem { actionId: "subtitles.delayReset" }
        MenuLine {}
        ActionMenuItem { actionId: "subtitles.loadDialog" }
        ActionMenuItem {
            // Opening the panel starts the search.
            actionId: "view.toggleSubtitlePanel"
            label: qsTr("Search online…")
            shortcutText: ""
        }
        ActionMenuItem { actionId: "subtitles.syncAudio" }
    }

    MenuLine {}

    ActionMenuItem {
        actionId: "view.togglePlaylist"
        markable: true
        marked: root.shell.panel === ShellVm.Playlist
    }
    ActionMenuItem {
        actionId: "view.toggleFullscreen"
        markable: true
        marked: root.shell.fullscreen
    }
    ActionMenuItem {
        actionId: "view.toggleStats"
        markable: true
        marked: root.shell.statsVisible
    }

    MenuLine {}

    ActionMenuItem { actionId: "app.settings" }
    ActionMenuItem { actionId: "updates.check" }
    ActionMenuItem { actionId: "app.quit" }
}
