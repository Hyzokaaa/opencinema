// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import OpenCinema.Vm
import "Format.js" as Format

// Bottom bar of the D2 design: progress on top, transport on the left,
// tracks, speed, volume and view buttons on the right. Narrow windows drop
// the least used items first.
Rectangle {
    id: bar

    required property PlayerVm player
    required property ShellVm shell
    required property ActionsVm actions
    required property PlaylistVm playlist

    // Something in the bar is being used: keep it on screen.
    readonly property bool busy: hover.hovered || speedMenu.visible || audioMenu.visible
    signal contextMenuRequested()

    color: Theme.bar
    implicitHeight: column.implicitHeight + 22

    Rectangle {
        anchors { left: parent.left; right: parent.right; top: parent.top }
        height: 1
        color: Theme.line
    }

    HoverHandler { id: hover }

    // The empty parts of the bar move the window too.
    DragHandler {
        target: null
        grabPermissions: PointerHandler.CanTakeOverFromHandlersOfDifferentType | PointerHandler.ApprovesTakeOverByAnything
        onActiveChanged: if (active && !bar.shell.fullscreen) bar.Window.window.startSystemMove()
    }

    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: bar.contextMenuRequested()
    }

    ColumnLayout {
        id: column
        anchors { left: parent.left; right: parent.right; top: parent.top }
        anchors { leftMargin: 16; rightMargin: 16; topMargin: 12 }
        spacing: 6

        SeekBar {
            objectName: "seekBar"
            Layout.fillWidth: true
            duration: bar.player.duration
            position: bar.player.position
            onSeekRequested: seconds => bar.actions.trigger("playback.seekTo", seconds)
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 4

            IconButton {
                objectName: "playButton"
                tip: bar.player.paused ? qsTr("Play") : qsTr("Pause")
                iconPath: bar.player.paused || !bar.player.hasMedia ? Icons.playFilled : Icons.pauseFilled
                filledIcon: true
                enabled: bar.player.hasMedia
                background: Rectangle { radius: width / 2; color: Theme.text }
                contentItem: Item {
                    SvgIcon {
                        anchors.centerIn: parent
                        path: bar.player.paused || !bar.player.hasMedia ? Icons.playFilled : Icons.pauseFilled
                        filled: true
                        color: "#111216"
                    }
                }
                onClicked: bar.actions.trigger("playback.togglePause")
            }
            IconButton {
                visible: bar.width > 560
                objectName: "previousButton"
                tip: qsTr("Previous")
                iconPath: Icons.previous
                enabled: bar.playlist.currentIndex > 0
                onClicked: bar.actions.trigger("playlist.previous")
            }
            IconButton {
                visible: bar.width > 560
                tip: qsTr("Stop")
                iconPath: Icons.stopFilled
                filledIcon: true
                iconSize: 18
                enabled: bar.player.hasMedia
                onClicked: bar.actions.trigger("playback.stop")
            }
            IconButton {
                visible: bar.width > 560
                objectName: "nextButton"
                tip: qsTr("Next")
                iconPath: Icons.next
                enabled: bar.playlist.currentIndex >= 0 && bar.playlist.currentIndex < bar.playlist.count - 1
                onClicked: bar.actions.trigger("playlist.next")
            }
            Text {
                objectName: "timeText"
                Layout.leftMargin: 8
                text: Format.time(bar.player.position) + " / " + Format.time(bar.player.duration)
                color: Theme.textDim
                font.pixelSize: Theme.fontSize
                font.features: { "tnum": 1 }
            }

            Item { Layout.fillWidth: true }

            PillButton {
                tip: qsTr("Audio track")
                iconPath: Icons.audio
                text: bar.player.audioShortName.length > 0 ? bar.player.audioShortName : "—"
                enabled: bar.player.audioTracks.length > 0
                onClicked: audioMenu.popup(this, 0, -audioMenu.implicitHeight - 4)

                StyledMenu {
                    id: audioMenu
                    actions: bar.actions
                    Instantiator {
                        model: bar.player.audioTracks
                        delegate: ActionMenuItem {
                            required property var modelData
                            actions: bar.actions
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
                }
            }
            PillButton {
                objectName: "subtitleButton"
                tip: qsTr("Subtitles")
                iconPath: Icons.subtitles
                text: bar.player.subtitleShortName.length > 0 ? bar.player.subtitleShortName : qsTr("Off")
                checked: bar.shell.panel === ShellVm.Subtitles
                onClicked: bar.actions.trigger("view.toggleSubtitlePanel")
            }
            PillButton {
                tip: qsTr("Speed")
                outlined: true
                Layout.leftMargin: 4
                Layout.rightMargin: 4
                text: Format.speed(bar.player.speed, Qt.locale()) + "×"
                enabled: bar.player.hasMedia
                onClicked: speedMenu.popup(this, 0, -speedMenu.implicitHeight - 4)

                StyledMenu {
                    id: speedMenu
                    actions: bar.actions
                    Instantiator {
                        model: [0.5, 0.75, 1.0, 1.25, 1.5, 2.0]
                        delegate: ActionMenuItem {
                            required property var modelData
                            actions: bar.actions
                            actionId: "playback.setSpeed"
                            arg: modelData
                            label: Format.speed(modelData, Qt.locale()) + "×"
                            shortcutText: ""
                            markable: true
                            marked: Math.abs(bar.player.speed - modelData) < 0.001
                        }
                        onObjectAdded: (index, object) => speedMenu.insertItem(index, object)
                        onObjectRemoved: (index, object) => speedMenu.removeItem(object)
                    }
                }
            }

            IconButton {
                visible: bar.width > 460
                tip: bar.player.muted ? qsTr("Unmute") : qsTr("Mute")
                implicitWidth: 36
                iconPath: bar.player.muted ? Icons.muted : Icons.volume
                onClicked: bar.actions.trigger("audio.toggleMute")
            }
            VolumeSlider {
                visible: bar.width > 640
                volume: bar.player.volume
                muted: bar.player.muted
                onVolumeRequested: percent => bar.actions.trigger("audio.setVolume", percent)
            }
            Text {
                visible: bar.width > 640
                Layout.preferredWidth: 48
                horizontalAlignment: Text.AlignRight
                text: bar.player.muted ? qsTr("Muted") : qsTr("%1%").arg(Math.round(bar.player.volume))
                color: Theme.textDim
                font.pixelSize: Theme.fontSize
                font.features: { "tnum": 1 }
            }

            IconButton {
                tip: qsTr("More options")
                iconPath: Icons.moreFilled
                filledIcon: true
                onClicked: bar.contextMenuRequested()
            }
            IconButton {
                objectName: "playlistButton"
                tip: qsTr("Playlist")
                iconPath: Icons.playlist
                checked: bar.shell.panel === ShellVm.Playlist
                onClicked: bar.actions.trigger("view.togglePlaylist")
            }
            IconButton {
                tip: bar.shell.fullscreen ? qsTr("Exit fullscreen") : qsTr("Fullscreen")
                iconPath: bar.shell.fullscreen ? Icons.exitFullscreen : Icons.fullscreen
                onClicked: bar.actions.trigger("view.toggleFullscreen")
            }
        }
    }
}
