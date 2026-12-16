// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls.Basic

// Square icon button. checked = the thing it opens is open.
Button {
    id: control

    property string iconPath
    property bool filledIcon: false
    property real iconSize: 20
    property real iconRotation: 0
    // Accent colour without the checked background.
    property bool accentIcon: false
    // Small filled mark at the bottom right ("" = none).
    property string badgePath
    property string tip

    implicitWidth: Theme.buttonSize
    implicitHeight: Theme.buttonSize
    padding: 0
    focusPolicy: Qt.NoFocus
    hoverEnabled: true
    opacity: enabled ? 1 : 0.35
    Accessible.name: tip

    // Hidden from the click until the pointer leaves: what the click did is
    // shown on screen, and the tip would cover it.
    property bool tipDismissed: false
    onPressed: tipDismissed = true
    onHoveredChanged: if (!hovered) tipDismissed = false
    ToolTip.visible: hovered && !tipDismissed && tip.length > 0
    ToolTip.text: tip
    ToolTip.delay: 700

    background: Rectangle {
        radius: 8
        color: control.checked ? Theme.accentSoft : (control.hovered && control.enabled ? Theme.hover : "transparent")
    }

    contentItem: Item {
        SvgIcon {
            anchors.centerIn: parent
            path: control.iconPath
            filled: control.filledIcon
            size: control.iconSize
            rotation: control.iconRotation
            color: control.checked || control.accentIcon ? Theme.accent : Theme.text
        }
        SvgIcon {
            objectName: "badge"
            visible: control.badgePath.length > 0
            x: parent.width / 2 + control.iconSize / 2 - width * 0.55
            y: parent.height / 2 + control.iconSize / 2 - height * 0.75
            path: control.badgePath
            filled: true
            size: Math.round(control.iconSize * 0.65)
            color: Theme.accent
        }
    }
}
