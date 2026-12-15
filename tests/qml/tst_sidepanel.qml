// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtTest
import OpenLumiere.Ui
import OpenLumiere.Vm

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
            subtitles: testSubtitles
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

        function test_listShowsTheFolderAndPlaysOnDoubleClick() {
            const view = findChild(panel, "playlistView")
            tryCompare(view, "count", 3)
            tryCompare(testPlaylist, "currentIndex", 0)
            const third = view.itemAtIndex(2)
            verify(third)
            // One click selects the row but does not change the file.
            mouseClick(third)
            verify(third.selected)
            // Past the double-click interval, or the next two make a triple.
            wait(Qt.styleHints.mouseDoubleClickInterval + 100)
            compare(testPlaylist.currentIndex, 0)
            mouseDoubleClickSequence(third)
            tryCompare(testPlaylist, "currentIndex", 2)
            compare(testPlayer.title, "Heavenly Delusion 03")
        }

        function test_onlineSearchListsResultsAndUsesOne() {
            testActions.trigger("view.toggleSubtitlePanel")
            testActions.trigger("subtitles.search")
            fixture.reportSearch()
            const view = findChild(panel, "resultsView")
            tryCompare(view, "count", 2)
            compare(testSubtitles.providers.length, 3)
            testActions.trigger("subtitles.use", "s1:1")
            compare(fixture.pendingDownload(), "s1:1")
            fixture.finishDownload()
            tryVerify(() => testSubtitles.results[0].loaded)
        }

        function test_zzScreenshots() {
            if (fixture.shotsDir.length === 0)
                skip("OL_QML_SHOTS not set")
            tryCompare(findChild(panel, "playlistView"), "count", 3)
            waitForRendering(panel)
            grabImage(root).save(fixture.shotsDir + "/panel-playlist.png")
            testActions.trigger("view.toggleSubtitlePanel")
            testActions.trigger("subtitles.search")
            fixture.reportSearch()
            tryCompare(findChild(panel, "resultsView"), "count", 2)
            waitForRendering(panel)
            grabImage(root).save(fixture.shotsDir + "/panel-subtitles.png")
        }
    }
}
