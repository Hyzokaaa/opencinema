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
    required property RecentVm recent
    // The Video submenu; null: not shown.
    property PictureVm picture: null

    ActionMenuItem { actionId: "file.openDialog" }

    StyledMenu {
        id: recentMenu
        objectName: "recentMenu"
        title: qsTr("Open recent")
        actions: root.actions
        implicitWidth: 360 // long names are cut, not widening the menu

        Instantiator {
            // Nothing opened yet: one grey line saying so.
            model: root.recent.items.length > 0 ? root.recent.items
                                                : [{ title: qsTr("No videos yet"), location: "", position: 0 }]
            delegate: ActionMenuItem {
                required property var modelData
                actions: root.actions
                actionId: modelData.location.length > 0 ? "file.open" : ""
                arg: modelData.location
                label: modelData.title
                // Where it was left.
                shortcutText: modelData.position >= 1 ? Format.time(modelData.position) : ""
                enabled: modelData.location.length > 0
            }
            onObjectAdded: (index, object) => recentMenu.insertItem(index, object)
            onObjectRemoved: (index, object) => recentMenu.removeItem(object)
        }
        MenuLine {}
        ActionMenuItem { actionId: "history.clearRecent" }
    }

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
        MenuLine {}
        ActionMenuItem { actionId: "video.saveFrameDialog" }
    }

    StyledMenu {
        id: videoMenu
        objectName: "videoMenu"
        title: qsTr("Video")
        actions: root.actions
        implicitWidth: 260
        enabled: root.picture !== null

        StyledMenu {
            id: aspectMenu
            title: qsTr("Aspect ratio")
            actions: root.actions
            Instantiator {
                model: root.picture ? root.picture.aspects : []
                delegate: ActionMenuItem {
                    required property var modelData
                    actions: root.actions
                    actionId: "video.aspect"
                    arg: modelData.value
                    label: modelData.title
                    markable: true
                    marked: root.picture && root.picture.aspect === modelData.value
                }
                onObjectAdded: (index, object) => aspectMenu.insertItem(index, object)
                onObjectRemoved: (index, object) => aspectMenu.removeItem(object)
            }
        }
        ActionMenuItem {
            actionId: "video.fill"
            markable: true
            marked: root.picture !== null && root.picture.fill
        }
        ActionMenuItem {
            actionId: "video.rotate"
            shortcutText: root.picture && root.picture.rotation !== 0 ? root.picture.rotation + "°" : ""
        }
        MenuLine {}
        ActionMenuItem {
            label: qsTr("Zoom")
            shortcutText: root.picture ? root.picture.zoomPercent + " %" : ""
            enabled: false
        }
        ActionMenuItem { actionId: "video.zoomStep"; arg: 1; label: qsTr("Zoom in") }
        ActionMenuItem { actionId: "video.zoomStep"; arg: -1; label: qsTr("Zoom out") }
        MenuLine {}
        ActionMenuItem {
            label: qsTr("Brightness")
            shortcutText: root.picture ? Format.signedNumber(root.picture.brightness) : ""
            enabled: false
        }
        ActionMenuItem { actionId: "video.brightnessStep"; arg: 5; label: qsTr("Brighter") }
        ActionMenuItem { actionId: "video.brightnessStep"; arg: -5; label: qsTr("Darker") }
        ActionMenuItem {
            label: qsTr("Contrast")
            shortcutText: root.picture ? Format.signedNumber(root.picture.contrast) : ""
            enabled: false
        }
        ActionMenuItem { actionId: "video.contrastStep"; arg: 5; label: qsTr("More contrast") }
        ActionMenuItem { actionId: "video.contrastStep"; arg: -5; label: qsTr("Less contrast") }
        ActionMenuItem {
            label: qsTr("Saturation")
            shortcutText: root.picture ? Format.signedNumber(root.picture.saturation) : ""
            enabled: false
        }
        ActionMenuItem { actionId: "video.saturationStep"; arg: 5; label: qsTr("More colour") }
        ActionMenuItem { actionId: "video.saturationStep"; arg: -5; label: qsTr("Less colour") }
        MenuLine {}
        ActionMenuItem { actionId: "video.resetPicture" }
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
        MenuLine {}
        ActionMenuItem {
            label: qsTr("Delay")
            shortcutText: Format.delay(root.player.audioDelay, Qt.locale())
            enabled: false
        }
        ActionMenuItem { actionId: "audio.delayStep"; arg: -0.1; label: qsTr("Play the sound 0.1 s earlier") }
        ActionMenuItem { actionId: "audio.delayStep"; arg: 0.1; label: qsTr("Play the sound 0.1 s later") }
        ActionMenuItem { actionId: "audio.delayReset" }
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
