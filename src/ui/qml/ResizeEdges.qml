// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick

// Invisible borders that resize a window without a system frame, through
// the system's own resize (startSystemResize).
Item {
    id: edges

    property int thickness: 6

    component Edge: MouseArea {
        property int edgesFlags: 0
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton
        onPressed: edges.Window.window.startSystemResize(edgesFlags)
    }

    // The pointer is on the top border (or a top corner): it is reaching for
    // the title bar, whose hover the border takes.
    readonly property bool topHovered: visible && (topEdge.containsMouse || topLeft.containsMouse || topRight.containsMouse)

    readonly property int t: thickness
    Edge { id: topEdge; x: edges.t; y: 0; width: parent.width - 2 * edges.t; height: edges.t; edgesFlags: Qt.TopEdge; cursorShape: Qt.SizeVerCursor }
    Edge { x: edges.t; y: parent.height - edges.t; width: parent.width - 2 * edges.t; height: edges.t; edgesFlags: Qt.BottomEdge; cursorShape: Qt.SizeVerCursor }
    Edge { x: 0; y: edges.t; width: edges.t; height: parent.height - 2 * edges.t; edgesFlags: Qt.LeftEdge; cursorShape: Qt.SizeHorCursor }
    Edge { x: parent.width - edges.t; y: edges.t; width: edges.t; height: parent.height - 2 * edges.t; edgesFlags: Qt.RightEdge; cursorShape: Qt.SizeHorCursor }
    Edge { id: topLeft; x: 0; y: 0; width: edges.t * 2; height: edges.t * 2; edgesFlags: Qt.TopEdge | Qt.LeftEdge; cursorShape: Qt.SizeFDiagCursor }
    Edge { id: topRight; x: parent.width - edges.t * 2; y: 0; width: edges.t * 2; height: edges.t * 2; edgesFlags: Qt.TopEdge | Qt.RightEdge; cursorShape: Qt.SizeBDiagCursor }
    Edge { x: 0; y: parent.height - edges.t * 2; width: edges.t * 2; height: edges.t * 2; edgesFlags: Qt.BottomEdge | Qt.LeftEdge; cursorShape: Qt.SizeBDiagCursor }
    Edge { x: parent.width - edges.t * 2; y: parent.height - edges.t * 2; width: edges.t * 2; height: edges.t * 2; edgesFlags: Qt.BottomEdge | Qt.RightEdge; cursorShape: Qt.SizeFDiagCursor }
}
