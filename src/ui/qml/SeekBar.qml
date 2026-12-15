// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import "Format.js" as Format

// Progress bar: grows on hover, shows the time under the pointer, seeks on
// press and while dragging.
Item {
    id: bar

    property real duration: 0
    property real position: 0
    signal seekRequested(real seconds)

    readonly property bool active: area.containsMouse || area.pressed
    readonly property real playedRatio: area.pressed ? dragRatio
                                      : (duration > 0 ? Math.min(1, Math.max(0, position / duration)) : 0)
    readonly property real hoverRatio: width > 0 ? Math.min(1, Math.max(0, area.mouseX / width)) : 0
    property real dragRatio: 0

    implicitHeight: 14
    enabled: duration > 0

    function ratioAt(x) {
        return width > 0 ? Math.min(1, Math.max(0, x / width)) : 0
    }

    function seekTo(x) {
        dragRatio = ratioAt(x)
        bar.seekRequested(dragRatio * duration)
    }

    Rectangle {
        id: groove
        anchors.verticalCenter: parent.verticalCenter
        width: parent.width
        height: bar.active ? 6 : 4
        radius: height / 2
        color: Theme.track
        Behavior on height { NumberAnimation { duration: 90 } }

        Rectangle {
            width: parent.width * bar.playedRatio
            height: parent.height
            radius: parent.radius
            color: Theme.accent
        }
    }

    Rectangle {
        id: hoverMark
        visible: area.containsMouse && !area.pressed && bar.enabled
        x: bar.hoverRatio * bar.width - 1
        anchors.verticalCenter: parent.verticalCenter
        width: 2
        height: 12
        color: Theme.text
    }

    Rectangle {
        id: knob
        visible: bar.active && bar.enabled
        x: bar.playedRatio * bar.width - width / 2
        anchors.verticalCenter: parent.verticalCenter
        width: 14
        height: 14
        radius: 7
        color: "white"
    }

    Rectangle {
        id: timeTip
        objectName: "timeTip"
        visible: bar.active && bar.enabled
        readonly property real ratio: area.pressed ? bar.dragRatio : bar.hoverRatio
        x: Math.min(bar.width - width, Math.max(0, ratio * bar.width - width / 2))
        y: -height - 8
        width: tipText.implicitWidth + 16
        height: tipText.implicitHeight + 8
        radius: 6
        color: "#d9000000"
        border.color: Theme.track

        Text {
            id: tipText
            objectName: "timeTipText"
            anchors.centerIn: parent
            text: Format.time(timeTip.ratio * bar.duration)
            color: Theme.text
            font.pixelSize: Theme.smallFontSize
            font.weight: Font.DemiBold
            font.features: { "tnum": 1 }
        }
    }

    MouseArea {
        id: area
        anchors.fill: parent
        anchors.topMargin: -6
        anchors.bottomMargin: -6
        hoverEnabled: true
        preventStealing: true
        cursorShape: bar.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
        onPressed: mouse => bar.seekTo(mouse.x)
        onPositionChanged: mouse => { if (pressed) bar.seekTo(mouse.x) }
    }
}
