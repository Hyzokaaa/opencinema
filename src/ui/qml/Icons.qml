// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

pragma Singleton

import QtQuick

// SVG paths on a 24×24 grid. Filled icons are marked in their names.
QtObject {
    readonly property string playFilled: "M7 5v14l12-7z"
    readonly property string pauseFilled: "M6 5h4v14H6z M14 5h4v14h-4z"
    readonly property string stopFilled: "M6 6h12v12H6z"
    readonly property string moreFilled: "M3.2 12a1.8 1.8 0 1 0 3.6 0a1.8 1.8 0 1 0 -3.6 0z M10.2 12a1.8 1.8 0 1 0 3.6 0a1.8 1.8 0 1 0 -3.6 0z M17.2 12a1.8 1.8 0 1 0 3.6 0a1.8 1.8 0 1 0 -3.6 0z"
    readonly property string previous: "M6 5v14 M18 6l-9 6 9 6z"
    readonly property string next: "M18 5v14 M6 6l9 6-9 6z"
    readonly property string volume: "M3 10v4h4l5 4V6L7 10z M16 9a4 4 0 0 1 0 6 M19 6a8 8 0 0 1 0 12"
    readonly property string muted: "M3 10v4h4l5 4V6L7 10z M16 9l5 6 M21 9l-5 6"
    readonly property string audio: "M9 18V5l12-2v13 M3 18a3 3 0 1 0 6 0a3 3 0 1 0 -6 0 M15 16a3 3 0 1 0 6 0a3 3 0 1 0 -6 0"
    readonly property string subtitles: "M5 5h14a2 2 0 0 1 2 2v10a2 2 0 0 1 -2 2H5a2 2 0 0 1 -2 -2V7a2 2 0 0 1 2 -2z M10 10.5a2 2 0 1 0 0 3 M17 10.5a2 2 0 1 0 0 3"
    readonly property string playlist: "M4 6h12 M4 12h9 M4 18h7 M16 14v6l5 -3z"
    readonly property string fullscreen: "M4 9V4h5 M20 9V4h-5 M4 15v5h5 M20 15v5h-5"
    readonly property string exitFullscreen: "M9 4v5H4 M15 4v5h5 M9 20v-5H4 M15 20v-5h5"
    readonly property string close: "M6 6l12 12 M18 6L6 18"
    readonly property string check: "M5 12l5 5 9 -10"
    readonly property string plus: "M12 5v14 M5 12h14"
    readonly property string undo: "M9 7H15a5 5 0 0 1 0 10H8 M9 7l3 -3 M9 7l3 3"
    readonly property string pin: "M9 4h6 M10 4v5l-3 4h10l-3 -4V4 M12 13v7"
    readonly property string download: "M12 4v11 M7 10l5 5 5 -5 M5 20h14"
    readonly property string folder: "M3 7a2 2 0 0 1 2 -2h4l2 2h8a2 2 0 0 1 2 2v8a2 2 0 0 1 -2 2H5a2 2 0 0 1 -2 -2z"
}
