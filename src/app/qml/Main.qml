// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Window
import OpenCinema.Mpv

Window {
    id: root

    required property url source
    required property string hwdec
    // > 0: open/close stress test, quits when done.
    required property int cycles

    property int completedCycles: 0

    width: 1280
    height: 720
    visible: true
    color: "black"
    title: "OpenCinema"

    Loader {
        id: videoLoader
        anchors.fill: parent
        focus: true
        sourceComponent: MpvVideoItem {
            source: root.source
            hwdec: root.hwdec
            onFileLoaded: if (root.cycles > 0) closeTimer.restart()
        }

        Keys.onPressed: event => {
            const video = videoLoader.item
            if (!video)
                return
            switch (event.key) {
            case Qt.Key_Space: video.togglePause(); break
            case Qt.Key_Left: video.seekRelative(-5); break
            case Qt.Key_Right: video.seekRelative(5); break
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
            const v = videoLoader.item
            if (!v)
                return "cycles " + root.completedCycles + "/" + root.cycles
            if (v.error.length > 0)
                return "error: " + v.error
            const s = v.stats
            const p = s["video-params"] || {}
            return [
                "hwdec      " + (s["hwdec-current"] || "no") + "  (requested " + v.hwdec + ")",
                "codec      " + (s["video-codec"] || "-"),
                "size       " + (p.w || 0) + "x" + (p.h || 0) + "  " + (p.pixelformat || ""),
                "fps        " + Number(s["estimated-vf-fps"] || 0).toFixed(2),
                "dropped    " + (s["frame-drop-count"] || 0) + " vo / " + (s["decoder-frame-drop-count"] || 0) + " dec",
                "time       " + Number(s["time-pos"] || 0).toFixed(1) + " / " + Number(s["duration"] || 0).toFixed(1),
                root.cycles > 0 ? "cycles     " + root.completedCycles + "/" + root.cycles : "",
                "",
                "space pause · ←/→ seek · f fullscreen · i stats · q quit",
            ].join("\n")
        }
    }

    // Stress test: close shortly after each load, reopen, repeat.
    Timer {
        id: closeTimer
        interval: 400
        onTriggered: {
            videoLoader.active = false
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
        onTriggered: videoLoader.active = true
    }
}
