// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import OpenLumiere.Vm
import "Format.js" as Format

// Progress bar: grows on hover, shows the time under the pointer, seeks on
// press and while dragging.
Item {
    id: bar

    property real duration: 0
    // Pictures for the moment under the pointer; null: only the time.
    property ThumbnailsVm thumbnails: null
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

    // The picture of the moment under the pointer, above the time.
    Rectangle {
        id: preview
        objectName: "seekPreview"
        readonly property bool shown: timeTip.visible && bar.thumbnails !== null && bar.thumbnails.available
                                      && bar.thumbnails.source.length > 0
        visible: shown
        width: picture.width + 4
        height: picture.height + 4
        x: Math.min(bar.width - width, Math.max(0, timeTip.ratio * bar.width - width / 2))
        y: timeTip.y - height - 4
        radius: 6
        color: "#d9000000"
        border.color: Theme.track
        Image {
            id: picture
            anchors.centerIn: parent
            readonly property real aspect: bar.thumbnails && bar.thumbnails.height > 0
                                           ? bar.thumbnails.width / bar.thumbnails.height : 16 / 9
            width: 192
            height: Math.round(width / aspect)
            source: bar.thumbnails ? bar.thumbnails.source : ""
            cache: false
            asynchronous: false
            fillMode: Image.PreserveAspectFit
        }
    }
    // Asks for the picture as the pointer moves (the latest wins).
    Connections {
        target: bar
        enabled: bar.thumbnails !== null && bar.thumbnails.available && bar.active
        function onHoverRatioChanged() { bar.thumbnails.request(bar.hoverRatio * bar.duration) }
        function onDragRatioChanged() { bar.thumbnails.request(bar.dragRatio * bar.duration) }
        function onActiveChanged() { if (bar.active) bar.thumbnails.request(bar.hoverRatio * bar.duration) }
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
