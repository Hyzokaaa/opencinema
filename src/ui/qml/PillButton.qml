// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls.Basic

// Icon (optional) plus a short text: audio "JA", subtitles "ES", speed "1.0×".
Button {
    id: control

    property string iconPath
    property bool outlined: false
    property string tip

    implicitHeight: 36
    implicitWidth: Math.max(44, row.implicitWidth + 20)
    padding: 0
    focusPolicy: Qt.NoFocus
    hoverEnabled: true
    opacity: enabled ? 1 : 0.35
    Accessible.name: tip.length > 0 ? tip + ": " + text : text

    ToolTip.visible: hovered && tip.length > 0
    ToolTip.text: tip
    ToolTip.delay: 700

    background: Rectangle {
        radius: 8
        color: control.checked ? Theme.accentSoft
             : control.outlined ? Theme.control
             : (control.hovered && control.enabled ? Theme.hover : "transparent")
        border.width: control.outlined ? 1 : 0
        border.color: Theme.track
    }

    contentItem: Item {
        Row {
            id: row
            anchors.centerIn: parent
            spacing: 6
            SvgIcon {
                visible: control.iconPath.length > 0
                anchors.verticalCenter: parent.verticalCenter
                path: control.iconPath
                size: 18
                color: control.checked ? Theme.accent : Theme.text
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: control.text
                color: control.checked ? Theme.accent : Theme.text
                font.pixelSize: Theme.fontSize
                font.weight: Font.Medium
                font.features: { "tnum": 1 }
            }
        }
    }
}
