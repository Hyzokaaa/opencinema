// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtTest
import OpenCinema.Ui
import OpenCinema.Vm

Item {
    id: root
    width: 1280
    height: 120

    Component {
        id: barComponent
        ControlBar {
            width: root.width
            anchors.bottom: parent.bottom
            player: testPlayer
            shell: testShell
            actions: testActions
            playlist: testPlaylist
        }
    }

    TestCase {
        name: "ControlBar"
        when: windowShown

        property var bar

        function init() {
            fixture.reset()
            bar = createTemporaryObject(barComponent, root)
            verify(bar)
            waitForRendering(bar)
        }

        function child(name) {
            const item = findChild(bar, name)
            verify(item, name)
            return item
        }

        function test_playButtonTogglesPause() {
            verify(!testPlayer.paused)
            mouseClick(child("playButton"))
            verify(testPlayer.paused)
            mouseClick(child("playButton"))
            verify(!testPlayer.paused)
        }

        function test_timeIsShown() {
            compare(child("timeText").text, "1:01 / 2:00")
        }

        function test_clickOnSeekBarSeeks() {
            const seek = child("seekBar")
            mouseClick(seek, seek.width / 2, seek.height / 2)
            fuzzyCompare(testPlayer.position, testPlayer.duration / 2, 1)
        }

        function test_seekBarShowsTimeUnderPointer() {
            const seek = child("seekBar")
            mouseMove(seek, seek.width / 4, seek.height / 2)
            const tip = findChild(seek, "timeTip")
            tryVerify(() => tip.visible)
            compare(findChild(seek, "timeTipText").text, "0:30")
        }

        function test_subtitleButtonOpensSubtitlesPanel() {
            const button = child("subtitleButton")
            compare(button.text, "ES")
            mouseClick(button)
            compare(testShell.panel, ShellVm.Subtitles)
            verify(button.checked)
            mouseClick(button)
            compare(testShell.panel, ShellVm.None)
        }

        function test_playlistButtonOpensPlaylist() {
            mouseClick(child("playlistButton"))
            compare(testShell.panel, ShellVm.Playlist)
            verify(child("playlistButton").checked)
        }

        function test_nextAndPreviousFollowTheFolder() {
            tryCompare(testPlaylist, "currentIndex", 0)
            verify(!child("previousButton").enabled)
            verify(child("nextButton").enabled)
            mouseClick(child("nextButton"))
            tryCompare(testPlaylist, "currentIndex", 1)
            verify(child("previousButton").enabled)
        }

        function test_withoutMediaTransportIsDisabled() {
            fixture.unload()
            verify(!child("playButton").enabled)
            verify(!child("seekBar").enabled)
        }

        function test_zzScreenshot() {
            if (fixture.shotsDir.length === 0)
                skip("OC_QML_SHOTS not set")
            const seek = child("seekBar")
            mouseMove(seek, seek.width * 0.64, seek.height / 2)
            wait(150)
            grabImage(root).save(fixture.shotsDir + "/controlbar.png")
        }
    }
}
