// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtTest
import OpenLumiere.Ui
import OpenLumiere.Vm

// Screenshots for the website: the player's own bars and panels over a
// still drawn for the website (scripts/landing-frame.py), given in OL_LANDING_FRAME.
// Skipped in normal runs.
Item {
    id: root
    width: 1280
    height: 720

    Rectangle { anchors.fill: parent; color: "black" }
    Image {
        anchors.fill: parent
        fillMode: Image.PreserveAspectFit
        source: fixture.landingFrame
    }

    Component {
        id: sceneComponent
        Item {
            anchors.fill: parent
            property alias panel: panel
            TitleBar {
                width: parent.width
                actions: testActions
                shell: testShell
                title: "Salt and Ember"
                position: "2 / 3"
                stayOnTop: "playing"
                windowButtons: true
                updateVersion: ""
            }
            ControlBar {
                width: parent.width - (panel.visible ? panel.width : 0)
                anchors.bottom: parent.bottom
                player: testPlayer
                shell: testShell
                actions: testActions
                playlist: testPlaylist
            }
            SidePanel {
                id: panel
                visible: false
                width: 360
                anchors { right: parent.right; top: parent.top; bottom: parent.bottom }
                player: testPlayer
                shell: testShell
                actions: testActions
                playlist: testPlaylist
                subtitles: testSubtitles
            }
        }
    }

    Component {
        id: menuComponent
        PlayerMenu {
            actions: testActions
            player: testPlayer
            shell: testShell
            recent: testRecent
        }
    }

    TestCase {
        name: "Landing"
        when: windowShown

        function test_shots() {
            if (fixture.shotsDir.length === 0 || fixture.landingFrame.length === 0)
                skip("set OL_QML_SHOTS and OL_LANDING_FRAME for the website's screenshots")
            fixture.reset()
            fixture.showFilmTime(31, 734)
            const scene = createTemporaryObject(sceneComponent, root)
            wait(300)
            grabImage(root).save(fixture.shotsDir + "/landing-player.png")

            scene.panel.visible = true
            testActions.trigger("view.toggleSubtitlePanel")
            testActions.trigger("subtitles.search")
            fixture.reportSearch()
            tryCompare(findChild(scene.panel, "resultsView"), "count", 2)
            wait(300)
            grabImage(root).save(fixture.shotsDir + "/landing-subtitles.png")
            testActions.trigger("view.closePanel")
            scene.panel.visible = false

            fixture.watchedTwoFilms()
            tryVerify(() => testRecent.items.length === 2)
            const menu = createTemporaryObject(menuComponent, root)
            menu.popup(root, 360, 140)
            tryVerify(() => menu.opened)
            wait(300)
            grabImage(root).save(fixture.shotsDir + "/landing-menu.png")
            menu.close()
        }
    }
}
