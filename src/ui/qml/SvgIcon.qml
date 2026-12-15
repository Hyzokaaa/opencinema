// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Shapes

// A path from Icons, stroked (or filled) in one colour.
Item {
    id: icon

    property string path
    property bool filled: false
    property color color: Theme.text
    property real size: 20

    implicitWidth: size
    implicitHeight: size

    // Drawn on the paths' own 24×24 grid and scaled as an item, around its
    // centre: ShapePath.scale shrinks a path around the path's centre, not
    // the grid's origin, which moved every icon below 24 px off centre.
    Shape {
        anchors.centerIn: parent
        width: 24
        height: 24
        scale: icon.size / 24
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeColor: icon.filled ? "transparent" : icon.color
            // The same visual weight as before at every size.
            strokeWidth: icon.filled ? 0 : 1.8 * 24 / icon.size
            fillColor: icon.filled ? icon.color : "transparent"
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin
            PathSvg { path: icon.path }
        }
    }
}
