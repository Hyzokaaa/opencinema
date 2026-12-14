// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Window
import OpenCinema.Vm
import OpenCinema.Video

Window {
    id: root

    required property PlayerVm player
    required property url source
    // > 0: open/close stress test, quits when done.
    required property int cycles

    property int completedCycles: 0

    width: 1280
    height: 720
    visible: true
    color: "black"
    title: player.title.length > 0 ? player.title + " — OpenCinema" : "OpenCinema"

    Component.onCompleted: if (source.toString().length > 0) player.open(source)

    Loader {
        id: surfaceLoader
        anchors.fill: parent
        sourceComponent: VideoSurface {
            backend: root.player.engine
        }
    }

    // TODO(E2): replace with ActionRegistry + KeymapService.
    Item {
        anchors.fill: parent
        focus: true
        Keys.onPressed: event => {
            switch (event.key) {
            case Qt.Key_Space: root.player.togglePause(); break
            case Qt.Key_Left: root.player.seekRelative(-5); break
            case Qt.Key_Right: root.player.seekRelative(5); break
            case Qt.Key_F: root.visibility = root.visibility === Window.FullScreen ? Window.Windowed : Window.FullScreen; break
            case Qt.Key_I: stats.visible = !stats.visible; break
            case Qt.Key_Q: Qt.quit(); break
            default: return
            }
            event.accepted = true
        }
    }

    Text {
        id: stats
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
                "",
                "space pause · ←/→ seek · f fullscreen · i stats · q quit",
            ].join("\n")
        }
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
