// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Window
import OpenCinema.Vm
import OpenCinema.Video

Window {
    id: root

    required property PlayerVm player
    required property ShellVm shell
    required property OsdVm osd
    required property url source
    // > 0: open/close stress test, quits when done.
    required property int cycles

    property int completedCycles: 0

    width: 1280
    height: 720
    visible: true
    color: "black"
    title: player.title.length > 0 ? player.title + " — OpenCinema" : "OpenCinema"
    visibility: shell.fullscreen ? Window.FullScreen : Window.Windowed
    // The window manager may leave fullscreen by itself (e.g. a shortcut).
    onVisibilityChanged: v => shell.syncFullscreen(v === Window.FullScreen)

    Component.onCompleted: if (source.toString().length > 0) player.open(source)

    Loader {
        id: surfaceLoader
        anchors.fill: parent
        sourceComponent: VideoSurface {
            backend: root.player.engine
        }
    }

    Text {
        id: stats
        visible: root.shell.statsVisible
        anchors { left: parent.left; top: parent.top; margins: 12 }
        color: "white"
        style: Text.Outline
        styleColor: "black"
        font.family: "monospace"
        font.pixelSize: 13
        text: {
            if (root.player.error.length > 0)
                return "error: " + root.player.error
            const s = root.player.stats
            return [
                "hwdec      " + (s.hwdec || "no"),
                "codec      " + (s.codec || "-"),
                "size       " + s.width + "x" + s.height + "  " + s.pixelFormat,
                "fps        " + Number(s.fps).toFixed(2),
                "dropped    " + s.droppedFrames + " vo / " + s.decoderDroppedFrames + " dec",
                "time       " + root.player.position.toFixed(1) + " / " + root.player.duration.toFixed(1),
                root.cycles > 0 ? "cycles     " + root.completedCycles + "/" + root.cycles : "",
            ].join("\n")
        }
    }

    // Transient messages: volume, speed, tracks…
    Rectangle {
        id: osdBox
        anchors { right: parent.right; top: parent.top; margins: 24 }
        width: osdText.implicitWidth + 28
        height: osdText.implicitHeight + 16
        radius: 6
        color: "#b0000000"
        opacity: root.osd.visible ? 1 : 0
        visible: opacity > 0
        Behavior on opacity { NumberAnimation { duration: 180 } }

        Text {
            id: osdText
            anchors.centerIn: parent
            color: "white"
            font.pixelSize: 22
            text: root.osd.text
        }
    }

    // Until there is a real UI (E3): what to press.
    Text {
        anchors { left: parent.left; bottom: parent.bottom; margins: 12 }
        visible: !root.player.hasMedia || root.shell.statsVisible
        color: "#c0ffffff"
        style: Text.Outline
        styleColor: "black"
        font.pixelSize: 13
        text: "space pause · ←/→ ±5 s · shift+←/→ ±60 s · ↑/↓/wheel volume · m mute · [ ] speed · a audio · s subtitles · f/double click fullscreen · i stats · q quit"
    }

    // Stress test: tear down surface and file, bring both back, repeat.
    Connections {
        target: root.player
        function onFileLoaded() {
            if (root.cycles > 0)
                closeTimer.restart()
        }
    }

    Timer {
        id: closeTimer
        interval: 400
        onTriggered: {
            surfaceLoader.active = false
            root.player.stop()
            root.completedCycles += 1
            console.info("cycle", root.completedCycles, "of", root.cycles)
            if (root.completedCycles >= root.cycles)
                Qt.quit()
            else
                reopenTimer.restart()
        }
    }

    Timer {
        id: reopenTimer
        interval: 100
        onTriggered: {
            surfaceLoader.active = true
            root.player.open(root.source)
        }
    }
}
