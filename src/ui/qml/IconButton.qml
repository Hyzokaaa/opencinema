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
    property string tip

    implicitWidth: Theme.buttonSize
    implicitHeight: Theme.buttonSize
    padding: 0
    focusPolicy: Qt.NoFocus
    hoverEnabled: true
    opacity: enabled ? 1 : 0.35
    Accessible.name: tip

    ToolTip.visible: hovered && tip.length > 0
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
            color: control.checked ? Theme.accent : Theme.text
        }
    }
}
