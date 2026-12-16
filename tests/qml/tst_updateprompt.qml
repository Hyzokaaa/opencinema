// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtTest
import OpenLumiere.Ui
import OpenLumiere.Vm

Item {
    id: root
    width: 900
    height: 300

    // Stand-in for a video frame behind the card.
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0; color: "#3a4a5c" }
            GradientStop { position: 1; color: "#1c2230" }
        }
    }

    Component {
        id: promptComponent
        UpdatePrompt {
            anchors { right: parent.right; top: parent.top; margins: 20; topMargin: 56 }
            actions: testActions
            updates: testUpdates
        }
    }

    TestCase {
        name: "UpdatePrompt"
        when: windowShown

        property var card

        function init() {
            fixture.reset()
            card = createTemporaryObject(promptComponent, root)
            verify(card)
        }

        function child(name) {
            const item = findChild(card, name)
            verify(item, name)
            return item
        }

        function test_showsAndCloses() {
            verify(!card.visible)
            fixture.announceUpdate()
            tryVerify(() => card.visible && card.opacity === 1)
            compare(child("updateTitle").text, "OpenLumière 0.1.0-beta.3 is available")
            mouseClick(child("notNowButton"))
            verify(!testUpdates.promptVisible)
            compare(testUpdates.version, "0.1.0-beta.3") // the title bar button stays
        }

        function test_skip() {
            fixture.announceUpdate()
            tryVerify(() => card.visible)
            mouseClick(child("skipLink"))
            verify(!testUpdates.promptVisible)
            compare(testUpdates.version, "")
        }

        function test_updatesItselfWhereItCan() {
            fixture.announceUpdate(true)
            tryVerify(() => card.visible)
            verify(child("installButton").visible)
            verify(!child("downloadButton").visible)
            compare(child("updateText").text, "You have 0.1.0-beta.2. OpenLumière will close, update and open again.")
            mouseClick(child("installButton"))
            tryCompare(child("updateText"), "text", "Downloading… 0 %")
            fixture.updateDownload(0.4)
            tryCompare(child("updateText"), "text", "Downloading… 40 %")
            verify(child("updateProgress").visible)
            verify(!child("installButton").enabled)
            if (fixture.shotsDir.length > 0) {
                waitForRendering(card)
                grabImage(root).save(fixture.shotsDir + "/update-prompt-downloading.png")
            }
            fixture.forgetUpdate()
        }

        function test_zzScreenshot() {
            if (fixture.shotsDir.length === 0)
                skip("OL_QML_SHOTS not set")
            fixture.announceUpdate()
            tryVerify(() => card.opacity === 1)
            waitForRendering(card)
            grabImage(root).save(fixture.shotsDir + "/update-prompt.png")
        }
    }
}
