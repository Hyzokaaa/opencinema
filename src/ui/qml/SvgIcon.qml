// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Shapes

// A path from Icons, stroked (or filled) in one colour.
Shape {
    id: icon

    property string path
    property bool filled: false
    property color color: Theme.text
    property real size: 20

    implicitWidth: size
    implicitHeight: size
    preferredRendererType: Shape.CurveRenderer

    ShapePath {
        scale: Qt.size(icon.size / 24, icon.size / 24)
        strokeColor: icon.filled ? "transparent" : icon.color
        strokeWidth: icon.filled ? 0 : 1.8
        fillColor: icon.filled ? icon.color : "transparent"
        capStyle: ShapePath.RoundCap
        joinStyle: ShapePath.RoundJoin
        PathSvg { path: icon.path }
    }
}
