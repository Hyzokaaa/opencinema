// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

pragma Singleton

import QtQuick

// Colours and sizes of the D2 design.
QtObject {
    readonly property color accent: "#2dd4bf"
    readonly property color accentSoft: "#1f2dd4bf"
    readonly property color textOnAccent: "#0b0c0f"

    readonly property color window: "#0b0c0f"
    readonly property color bar: "#15161a"
    readonly property color panel: "#121317"
    readonly property color line: "#23252b"
    readonly property color rowLine: "#1d1f24"
    readonly property color track: "#2c2f36"
    readonly property color control: "#1c1e23"
    readonly property color hover: "#23252b"
    readonly property color selected: "#2c3038"
    readonly property color menu: "#1c1e23"

    readonly property color text: "#e8e9ec"
    readonly property color textDim: "#b4b8c0"
    readonly property color textMuted: "#9ca0a9"

    readonly property int fontSize: 13
    readonly property int smallFontSize: 12
    readonly property int buttonSize: 44
    readonly property int panelWidth: 360
    // How long the pointer may rest before controls and cursor hide.
    readonly property int idleMs: 1000
}
