// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtTest
import OpenCinema.Ui
import OpenCinema.Vm

Item {
    id: root
    width: 360
    height: 600

    Component {
        id: panelComponent
        SidePanel {
            anchors.fill: parent
            player: testPlayer
            shell: testShell
            actions: testActions
            playlist: testPlaylist
        }
    }

    TestCase {
        name: "SidePanel"
        when: windowShown

        property var panel

        function init() {
            fixture.reset()
            testActions.trigger("view.togglePlaylist")
            panel = createTemporaryObject(panelComponent, root)
            verify(panel)
            waitForRendering(panel)
        }

        function test_playlistIsTheFirstTab() {
            verify(findChild(panel, "playlistTab").current)
            verify(!findChild(panel, "subtitlesTab").current)
        }

        function test_tabsSwitchPages() {
            mouseClick(findChild(panel, "subtitlesTab"))
            compare(testShell.panel, ShellVm.Subtitles)
            mouseClick(findChild(panel, "playlistTab"))
            compare(testShell.panel, ShellVm.Playlist)
            // Clicking the current tab does not close the panel.
            mouseClick(findChild(panel, "playlistTab"))
            compare(testShell.panel, ShellVm.Playlist)
        }

        function test_listShowsTheFolderAndPlaysOnClick() {
            const view = findChild(panel, "playlistView")
            tryCompare(view, "count", 3)
            tryCompare(testPlaylist, "currentIndex", 0)
            const third = view.itemAtIndex(2)
            verify(third)
            mouseClick(third)
            tryCompare(testPlaylist, "currentIndex", 2)
            compare(testPlayer.title, "Heavenly Delusion 03.mkv")
        }

        function test_zzScreenshots() {
            if (fixture.shotsDir.length === 0)
                skip("OC_QML_SHOTS not set")
            tryCompare(findChild(panel, "playlistView"), "count", 3)
            waitForRendering(panel)
            grabImage(root).save(fixture.shotsDir + "/panel-playlist.png")
            testActions.trigger("view.toggleSubtitlePanel")
            waitForRendering(panel)
            grabImage(root).save(fixture.shotsDir + "/panel-subtitles.png")
        }
    }
}
