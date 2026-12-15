// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick

// 0–100 % by dragging; keys and wheel can go up to the engine maximum, which
// shows as a full bar.
Item {
    id: slider

    property real volume: 100
    property bool muted: false
    signal volumeRequested(real percent)

    readonly property real shownRatio: muted ? 0 : Math.min(1, Math.max(0, volume / 100))

    implicitWidth: 72
    implicitHeight: 24

    function request(x) {
        slider.volumeRequested(Math.round(Math.min(1, Math.max(0, x / width)) * 100))
    }

    Rectangle {
        anchors.verticalCenter: parent.verticalCenter
        width: parent.width
        height: 4
        radius: 2
        color: Theme.track

        Rectangle {
            width: parent.width * slider.shownRatio
            height: parent.height
            radius: 2
            color: Theme.text
        }
    }

    Rectangle {
        x: slider.shownRatio * slider.width - width / 2
        anchors.verticalCenter: parent.verticalCenter
        width: 12
        height: 12
        radius: 6
        color: "white"
    }

    MouseArea {
        anchors.fill: parent
        anchors.leftMargin: -6
        anchors.rightMargin: -6
        preventStealing: true
        cursorShape: Qt.PointingHandCursor
        onPressed: mouse => slider.request(mouse.x - 6)
        onPositionChanged: mouse => { if (pressed) slider.request(mouse.x - 6) }
    }
}
