// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import OpenLumiere.Vm

// A made-up frame with a sample line, drawn as the subtitle settings say
// (sizes as the player scales them: pixels of a 720-line picture).
// The same changes show at once on the video that is playing.
Rectangle {
    id: preview

    required property SettingsVm settings

    readonly property var s: {
        settings.revision
        return {
            size: settings.value("subtitleStyle.size"),
            font: settings.value("subtitleStyle.font"),
            bold: settings.value("subtitleStyle.bold"),
            color: settings.value("subtitleStyle.color"),
            border: settings.value("subtitleStyle.border"),
            borderColor: settings.value("subtitleStyle.borderColor"),
            shadow: settings.value("subtitleStyle.shadow"),
            background: settings.value("subtitleStyle.background"),
            raise: settings.value("subtitleStyle.raise"),
        }
    }
    readonly property real unit: height / 720
    readonly property real outline: ({ none: 0, thin: 1.5, normal: 3, thick: 5 })[s.border] * unit * 1.3

    height: Math.round(Math.min(width * 9 / 16, 170))
    radius: 10
    clip: true
    // Sky, a bright band and dark ground: a box helps on the bright part.
    gradient: Gradient {
        GradientStop { position: 0.0; color: "#2d4a6b" }
        GradientStop { position: 0.55; color: "#c9a97a" }
        GradientStop { position: 0.72; color: "#e8dcc2" }
        GradientStop { position: 1.0; color: "#1f2a24" }
    }

    Item {
        id: line
        anchors.horizontalCenter: parent.horizontalCenter
        y: preview.height - height - (22 * preview.unit + preview.s.raise / 100 * preview.height)
        width: sample.implicitWidth
        height: sample.implicitHeight

        Rectangle {
            visible: preview.s.background !== "none"
            anchors.fill: parent
            anchors.margins: -Math.max(3, 6 * preview.unit)
            color: preview.s.background === "solid" ? "#000000" : "#99000000"
        }
        // Shadow, then the outline (copies around the text), then the text.
        Text {
            visible: preview.s.shadow
            x: Math.max(1.5, 2 * preview.unit * 2)
            y: x
            text: sample.text
            font: sample.font
            color: "#c0000000"
        }
        Repeater {
            model: preview.outline > 0 ? 8 : 0
            delegate: Text {
                required property int index
                readonly property real angle: index * Math.PI / 4
                x: Math.cos(angle) * Math.max(0.6, preview.outline)
                y: Math.sin(angle) * Math.max(0.6, preview.outline)
                text: sample.text
                font: sample.font
                color: preview.s.borderColor
            }
        }
        Text {
            id: sample
            objectName: "previewText"
            text: qsTr("This is how your subtitles will look.")
            color: preview.s.color
            font.family: preview.s.font.length > 0 ? preview.s.font : "sans-serif"
            font.bold: preview.s.bold
            font.pixelSize: Math.max(6, 55 * preview.s.size / 100 * preview.unit)
        }
    }
}
