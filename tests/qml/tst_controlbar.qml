// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtTest
import OpenLumiere.Ui
import OpenLumiere.Vm

Item {
    id: root
    width: 1280
    height: 120

    Component {
        id: signalSpy
        SignalSpy {}
    }

    Component {
        id: barComponent
        ControlBar {
            width: root.width
            anchors.bottom: parent.bottom
            player: testPlayer
            shell: testShell
            actions: testActions
            playlist: testPlaylist
            thumbnails: testThumbnails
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

        function test_playlistButtonOpensAndClosesThePanel() {
            mouseClick(child("playlistButton"))
            compare(testShell.panel, ShellVm.Playlist)
            verify(child("playlistButton").checked)
            // Any page open: the same button closes the panel.
            testActions.trigger("view.toggleSubtitlePanel")
            compare(testShell.panel, ShellVm.Subtitles)
            mouseClick(child("playlistButton"))
            compare(testShell.panel, ShellVm.None)
            verify(!child("playlistButton").checked)
        }

        function test_nextAndPreviousFollowTheFolder() {
            tryCompare(testPlaylist, "currentIndex", 0)
            verify(!child("previousButton").enabled)
            verify(child("nextButton").enabled)
            mouseClick(child("nextButton"))
            tryCompare(testPlaylist, "currentIndex", 1)
            verify(child("previousButton").enabled)
        }

        function test_openButtonAsksForAFile() {
            const opened = signalSpy.createObject(root, { target: testShell, signalName: "openFileRequested" })
            mouseClick(child("openButton"))
            compare(opened.count, 1)
        }

        function test_withoutMediaTransportIsDisabled() {
            fixture.unload()
            verify(!child("playButton").enabled)
            verify(!child("seekBar").enabled)
        }

        function test_previewOfTheMomentUnderThePointer() {
            const seek = child("seekBar")
            const preview = child("seekPreview")
            verify(testThumbnails.available) // the fixture plays a local video
            mouseMove(seek, seek.width * 0.5, seek.height / 2)
            tryVerify(() => fixture.deliverThumbnail() >= 0)
            tryVerify(() => preview.visible)
            verify(Math.abs(testThumbnails.position - testPlayer.duration * 0.5) < testPlayer.duration * 0.02)
            mouseMove(root, 5, 5) // away
            tryVerify(() => !preview.visible)
        }

        function test_zzScreenshot() {
            if (fixture.shotsDir.length === 0)
                skip("OL_QML_SHOTS not set")
            const seek = child("seekBar")
            mouseMove(seek, seek.width * 0.64, seek.height / 2)
            fixture.deliverThumbnail()
            wait(150)
            grabImage(root).save(fixture.shotsDir + "/controlbar.png")
        }
    }
}
