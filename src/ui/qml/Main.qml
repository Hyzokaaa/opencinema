// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs
import QtQuick.Window
import OpenCinema.Vm
import OpenCinema.Video

// Player window (design D2). Windowed: the bar sits under the video and
// stays. Fullscreen: the bar floats over the video and hides with the
// pointer. The title and the cursor hide in both.
Window {
    id: root

    required property PlayerVm player
    required property ShellVm shell
    required property OsdVm osd
    required property ActionsVm actions
    required property PlaylistVm playlist
    required property SubtitlesVm subtitles
    required property url source
    // > 0: open/close stress test, quits when done.
    required property int cycles

    property int completedCycles: 0
    property bool pointerIdle: false

    // Controls stay while anything needs them.
    readonly property bool chromeVisible: !pointerIdle || !player.hasMedia || player.paused
                                          || controlBar.busy || contextMenu.visible || shell.panel !== ShellVm.None

    function wake() {
        pointerIdle = false
        idleTimer.restart()
    }

    width: 1280
    height: 720
    minimumWidth: 480
    minimumHeight: 300
    visible: true
    color: Theme.window
    title: player.title.length > 0 ? player.title + " — OpenCinema" : "OpenCinema"
    visibility: shell.fullscreen ? Window.FullScreen : Window.Windowed
    // The window manager may leave fullscreen by itself (e.g. a shortcut).
    onVisibilityChanged: v => shell.syncFullscreen(v === Window.FullScreen)

    Component.onCompleted: if (source.toString().length > 0) actions.trigger("file.open", source)

    Timer {
        id: idleTimer
        interval: Theme.idleMs
        running: true
        onTriggered: root.pointerIdle = true
    }

    Item {
        id: content
        anchors.fill: parent

        HoverHandler {
            onPointChanged: root.wake()
            cursorShape: root.chromeVisible ? Qt.ArrowCursor : Qt.BlankCursor
        }

        Item {
            id: videoArea
            anchors {
                left: parent.left
                top: parent.top
                right: sidePanel.visible ? sidePanel.left : parent.right
                bottom: root.shell.fullscreen ? parent.bottom : controlBar.top
            }
            clip: true

            Loader {
                id: surfaceLoader
                anchors.fill: parent
                sourceComponent: VideoSurface {
                    backend: root.player.engine
                }
            }

            // Drag anywhere on the video to move the window.
            DragHandler {
                target: null
                grabPermissions: PointerHandler.CanTakeOverFromHandlersOfDifferentType | PointerHandler.ApprovesTakeOverByAnything
                onActiveChanged: if (active && !root.shell.fullscreen) root.startSystemMove()
            }

            TapHandler {
                acceptedButtons: Qt.RightButton
                onTapped: contextMenu.popup()
            }

            Rectangle {
                anchors { left: parent.left; right: parent.right; top: parent.top }
                height: 72
                visible: root.player.hasMedia
                opacity: root.chromeVisible ? 1 : 0
                Behavior on opacity { NumberAnimation { duration: 200 } }
                gradient: Gradient {
                    GradientStop { position: 0; color: "#b30b0c0f" }
                    GradientStop { position: 1; color: "transparent" }
                }
                Text {
                    anchors { left: parent.left; right: parent.right; top: parent.top; margins: 20 }
                    text: root.player.title
                    elide: Text.ElideRight
                    color: Theme.text
                    style: Text.Outline
                    styleColor: "#80000000"
                    font.pixelSize: 15
                    font.weight: Font.DemiBold
                }
            }

            // Nothing loaded: how to start.
            Column {
                anchors.centerIn: parent
                visible: !root.player.hasMedia && root.cycles === 0
                spacing: 14

                SvgIcon {
                    anchors.horizontalCenter: parent.horizontalCenter
                    path: Icons.folder
                    size: 40
                    color: Theme.textMuted
                }
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: root.player.error.length > 0 ? qsTr("Could not play the file") : qsTr("Open a video")
                    color: Theme.text
                    font.pixelSize: 18
                    font.weight: Font.DemiBold
                }
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: Math.min(implicitWidth, videoArea.width - 48)
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    text: root.player.error.length > 0 ? root.player.error
                          : qsTr("Drop a file here or press %1.").arg(root.actions.shortcut("file.openDialog"))
                    color: Theme.textDim
                    font.pixelSize: Theme.fontSize
                }
                Button {
                    anchors.horizontalCenter: parent.horizontalCenter
                    focusPolicy: Qt.NoFocus
                    text: root.actions.title("file.openDialog")
                    onClicked: root.actions.trigger("file.openDialog")
                    background: Rectangle {
                        implicitHeight: 36
                        radius: 8
                        color: parent.hovered ? Qt.lighter(Theme.accent, 1.1) : Theme.accent
                    }
                    contentItem: Text {
                        text: parent.text
                        color: Theme.textOnAccent
                        font.pixelSize: Theme.fontSize
                        font.weight: Font.DemiBold
                        leftPadding: 16
                        rightPadding: 16
                        verticalAlignment: Text.AlignVCenter
                    }
                }
            }

            Text {
                id: stats
                visible: root.shell.statsVisible
                anchors { left: parent.left; top: parent.top; margins: 16; topMargin: 56 }
                color: "white"
                style: Text.Outline
                styleColor: "black"
                font.family: "monospace"
                font.pixelSize: 13
                text: {
                    const s = root.player.stats
                    return [
                        "hwdec      " + (s.hwdec || "no"),
                        "codec      " + (s.codec || "-"),
                        "size       " + s.width + "x" + s.height + "  " + s.pixelFormat,
                        "fps        " + Number(s.fps).toFixed(2),
                        "dropped    " + s.droppedFrames + " vo / " + s.decoderDroppedFrames + " dec",
                        "time       " + root.player.position.toFixed(1) + " / " + root.player.duration.toFixed(1),
                        "engine     " + s.engineVersion,
                        root.cycles > 0 ? "cycles     " + root.completedCycles + "/" + root.cycles : "",
                    ].join("\n")
                }
            }

            // Transient messages: volume, speed, tracks…
            Rectangle {
                id: osdBox
                // Below the title line, so a long message never covers it.
                anchors { right: parent.right; top: parent.top; margins: 20; topMargin: 64 }
                width: osdText.implicitWidth + 28
                height: osdText.implicitHeight + 16
                radius: 8
                color: "#c0000000"
                opacity: root.osd.visible ? 1 : 0
                visible: opacity > 0
                Behavior on opacity { NumberAnimation { duration: 180 } }

                Text {
                    id: osdText
                    anchors.centerIn: parent
                    color: "white"
                    font.pixelSize: 20
                    text: root.osd.text
                }
            }
        }

        ControlBar {
            id: controlBar
            player: root.player
            shell: root.shell
            actions: root.actions
            playlist: root.playlist
            anchors {
                left: parent.left
                right: sidePanel.visible ? sidePanel.left : parent.right
                bottom: parent.bottom
            }
            opacity: !root.shell.fullscreen || root.chromeVisible ? 1 : 0
            visible: opacity > 0
            Behavior on opacity { NumberAnimation { duration: 200 } }
            onContextMenuRequested: contextMenu.popup()
        }

        SidePanel {
            id: sidePanel
            objectName: "sidePanel"
            playlist: root.playlist
            subtitles: root.subtitles
            player: root.player
            shell: root.shell
            actions: root.actions
            visible: root.shell.panel !== ShellVm.None
            width: Theme.panelWidth
            anchors { right: parent.right; top: parent.top; bottom: parent.bottom }
        }

        DropArea {
            id: drop
            anchors.fill: parent
            onEntered: drag => drag.accept(Qt.CopyAction)
            onDropped: drop => {
                if (drop.hasUrls && drop.urls.length > 0)
                    root.actions.trigger("file.open", drop.urls[0])
            }

            Rectangle {
                anchors.fill: parent
                anchors.margins: 12
                visible: drop.containsDrag
                radius: 12
                color: "#402dd4bf"
                border.color: Theme.accent
                border.width: 2
                Text {
                    anchors.centerIn: parent
                    text: qsTr("Drop to open")
                    color: Theme.text
                    font.pixelSize: 20
                    font.weight: Font.DemiBold
                }
            }
        }
    }

    PlayerMenu {
        id: contextMenu
        actions: root.actions
        player: root.player
        shell: root.shell
    }

    FileDialog {
        id: openDialog
        title: qsTr("Open video")
        nameFilters: [
            qsTr("Videos (%1)").arg("*.mkv *.mp4 *.m4v *.webm *.avi *.mov *.wmv *.ts *.m2ts *.mpg *.mpeg *.flv *.ogv"),
            qsTr("All files (*)"),
        ]
        onAccepted: root.actions.trigger("file.open", selectedFile)
    }

    FileDialog {
        id: subtitleDialog
        title: qsTr("Load subtitle file")
        nameFilters: [
            qsTr("Subtitles (%1)").arg("*.srt *.ass *.ssa *.vtt *.sub *.sup"),
            qsTr("All files (*)"),
        ]
        onAccepted: root.actions.trigger("subtitles.load", selectedFile)
    }

    Connections {
        target: root.shell
        // Opening the subtitles panel searches right away: one click less.
        function onPanelChanged() {
            if (root.shell.panel === ShellVm.Subtitles && root.subtitles.available
                    && root.subtitles.phase === "idle" && root.actions.isEnabled("subtitles.search"))
                root.actions.trigger("subtitles.search")
        }
        function onOpenFileRequested() { openDialog.open() }
        function onLoadSubtitleRequested() { subtitleDialog.open() }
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
            root.actions.trigger("playback.stop")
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
            root.actions.trigger("file.open", root.source)
        }
    }
}
