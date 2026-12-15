// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtTest
import OpenLumiere.Ui
import OpenLumiere.Vm

Item {
    id: root
    width: 900
    height: 200

    Rectangle { anchors.fill: parent; color: "#303540" }

    Component {
        id: barComponent
        TitleBar {
            width: root.width
            actions: testActions
            shell: testShell
            title: "Episode 3.mkv"
            position: "3 / 12"
            stayOnTop: "never"
            windowButtons: true
            updateVersion: testUpdates.version
        }
    }

    TestCase {
        name: "TitleBar"
        when: windowShown

        property var bar

        function init() {
            fixture.reset()
            bar = createTemporaryObject(barComponent, root)
            verify(bar)
            waitForRendering(bar)
        }

        function test_updateButtonOnlyWhenThereIsANewVersion() {
            const button = findChild(bar, "updateButton")
            verify(button)
            verify(!button.visible)
            fixture.announceUpdate()
            tryCompare(bar, "updateVersion", "0.1.0-beta.3")
            verify(button.visible)
            compare(button.tip, "OpenLumière 0.1.0-beta.3 is available")
            testActions.trigger("updates.dismiss")
            verify(!testUpdates.promptVisible)
            mouseClick(button)
            verify(testUpdates.promptVisible) // opens the prompt again
        }

        function test_zzScreenshot() {
            if (fixture.shotsDir.length === 0)
                skip("set OL_QML_SHOTS to save screenshots")
            fixture.announceUpdate()
            tryCompare(bar, "updateVersion", "0.1.0-beta.3")
            waitForRendering(bar)
            grabImage(root).save(fixture.shotsDir + "/titlebar-update.png")
        }
    }
}
