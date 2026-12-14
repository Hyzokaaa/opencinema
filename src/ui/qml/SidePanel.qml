// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import OpenCinema.Vm

// Right panel with two pages: playlist (first, the usual one) and subtitles.
Rectangle {
    id: panel

    required property PlayerVm player
    required property ShellVm shell
    required property ActionsVm actions

    readonly property bool showingSubtitles: shell.panel === ShellVm.Subtitles

    color: Theme.panel

    Rectangle {
        anchors { left: parent.left; top: parent.top; bottom: parent.bottom }
        width: 1
        color: Theme.line
    }

    component Tab: Button {
        id: tab
        property bool current: false
        implicitHeight: 44
        focusPolicy: Qt.NoFocus
        background: Rectangle {
            color: "transparent"
            Rectangle {
                anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
                height: 2
                color: tab.current ? Theme.accent : "transparent"
            }
        }
        contentItem: Text {
            text: tab.text
            color: tab.current ? Theme.text : Theme.textMuted
            font.pixelSize: 14
            font.weight: Font.DemiBold
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
    }

    component SectionTitle: Text {
        color: Theme.textMuted
        font.pixelSize: Theme.smallFontSize
        font.weight: Font.DemiBold
        font.capitalization: Font.AllUppercase
        font.letterSpacing: 0.5
    }

    component Row_: Rectangle {
        id: row
        property bool current: false
        property alias hovered: rowHover.hovered
        implicitHeight: 40
        color: current ? Theme.accentSoft : (rowHover.hovered ? Theme.hover : "transparent")
        HoverHandler { id: rowHover }
        Rectangle {
            anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
            height: 1
            color: Theme.rowLine
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: 1
        spacing: 0

        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 12
            Layout.rightMargin: 8
            Layout.topMargin: 6
            spacing: 4

            Tab {
                objectName: "playlistTab"
                text: qsTr("Playlist")
                current: !panel.showingSubtitles
                onClicked: if (!current) panel.actions.trigger("view.togglePlaylist")
            }
            Tab {
                objectName: "subtitlesTab"
                text: qsTr("Subtitles")
                current: panel.showingSubtitles
                onClicked: if (!current) panel.actions.trigger("view.toggleSubtitlePanel")
            }
            Item { Layout.fillWidth: true }
            IconButton {
                tip: qsTr("Close panel")
                iconPath: Icons.close
                iconSize: 18
                onClicked: panel.actions.trigger("view.closePanel")
            }
        }
        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.line }

        // Playlist page. The folder playlist arrives in E4; for now, what is playing.
        ColumnLayout {
            visible: !panel.showingSubtitles
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            Row_ {
                visible: panel.player.hasMedia
                Layout.fillWidth: true
                implicitHeight: 56
                current: true
                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 16
                    anchors.rightMargin: 16
                    spacing: 12
                    SvgIcon { path: Icons.playFilled; filled: true; size: 16; color: Theme.accent }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2
                        Text {
                            Layout.fillWidth: true
                            text: panel.player.title
                            elide: Text.ElideMiddle
                            color: Theme.text
                            font.pixelSize: Theme.fontSize
                            font.weight: Font.DemiBold
                        }
                        Text {
                            text: panel.player.paused ? qsTr("Paused") : qsTr("Playing")
                            color: Theme.textDim
                            font.pixelSize: Theme.smallFontSize
                        }
                    }
                }
            }
            Text {
                Layout.fillWidth: true
                Layout.margins: 16
                text: panel.player.hasMedia
                      ? qsTr("Other files in the same folder will be listed here.")
                      : qsTr("Nothing is playing.")
                wrapMode: Text.WordWrap
                color: Theme.textMuted
                font.pixelSize: Theme.smallFontSize
            }
            Item { Layout.fillHeight: true }
        }

        // Subtitles page.
        ColumnLayout {
            visible: panel.showingSubtitles
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            SectionTitle {
                Layout.margins: 16
                Layout.bottomMargin: 6
                text: qsTr("Tracks")
            }
            Row_ {
                id: offRow
                Layout.fillWidth: true
                current: !panel.player.subtitleSelected
                TapHandler { onTapped: panel.actions.trigger("tracks.selectSubtitle", -1) }
                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 16
                    anchors.rightMargin: 16
                    spacing: 12
                    SvgIcon { path: Icons.check; size: 16; color: Theme.accent; opacity: offRow.current ? 1 : 0 }
                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Off")
                        color: Theme.textDim
                        font.pixelSize: Theme.fontSize
                    }
                }
            }
            Repeater {
                model: panel.player.subtitleTracks
                delegate: Row_ {
                    id: trackRow
                    required property var modelData
                    Layout.fillWidth: true
                    current: modelData.selected
                    TapHandler { onTapped: panel.actions.trigger("tracks.selectSubtitle", trackRow.modelData.id) }
                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 16
                        anchors.rightMargin: 16
                        spacing: 12
                        SvgIcon { path: Icons.check; size: 16; color: Theme.accent; opacity: trackRow.current ? 1 : 0 }
                        Text {
                            Layout.fillWidth: true
                            text: trackRow.modelData.label
                            elide: Text.ElideRight
                            color: Theme.text
                            font.pixelSize: Theme.fontSize
                            font.weight: trackRow.current ? Font.DemiBold : Font.Normal
                        }
                        Text {
                            text: trackRow.modelData.external ? qsTr("file") : trackRow.modelData.codec.toUpperCase()
                            color: Theme.textMuted
                            font.pixelSize: Theme.smallFontSize
                        }
                    }
                }
            }
            Button {
                Layout.margins: 16
                Layout.topMargin: 12
                focusPolicy: Qt.NoFocus
                enabled: panel.player.hasMedia
                text: panel.actions.title("subtitles.loadDialog")
                onClicked: panel.actions.trigger("subtitles.loadDialog")
                background: Rectangle {
                    implicitHeight: 36
                    radius: 8
                    color: parent.hovered ? Theme.hover : Theme.control
                    border.color: Theme.track
                }
                contentItem: Text {
                    text: parent.text
                    color: parent.enabled ? Theme.text : Theme.textMuted
                    font.pixelSize: Theme.fontSize
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    leftPadding: 12
                    rightPadding: 12
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.margins: 16
                Layout.topMargin: 8
                SectionTitle { text: qsTr("Search online") }
                Item { Layout.fillWidth: true }
                Rectangle {
                    implicitWidth: soon.implicitWidth + 16
                    implicitHeight: soon.implicitHeight + 4
                    radius: height / 2
                    color: Theme.hover
                    Text {
                        id: soon
                        anchors.centerIn: parent
                        text: qsTr("coming soon")
                        color: Theme.textMuted
                        font.pixelSize: 11
                    }
                }
            }

            Item { Layout.fillHeight: true }

            Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.line }
            Text {
                Layout.fillWidth: true
                Layout.margins: 16
                text: qsTr("Delay and sync: right click › Subtitles (Z / X).")
                wrapMode: Text.WordWrap
                color: Theme.textMuted
                font.pixelSize: Theme.smallFontSize
            }
        }
    }
}
