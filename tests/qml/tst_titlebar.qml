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
            stayOnTop: { testSettings.revision; return testSettings.value("interface.stayOnTop") }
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

        function test_pinStepsThroughTheModes() {
            const pin = findChild(bar, "pinButton")
            const badge = findChild(pin, "badge")
            testActions.trigger("settings.set", { key: "interface.stayOnTop", value: "never" })
            compare(bar.stayOnTop, "never")
            compare(pin.iconRotation, 45) // lying down
            verify(!pin.checked && !badge.visible)
            compare(pin.tip, "Stay on top: Normal (click to change)")
            mouseClick(pin)
            compare(bar.stayOnTop, "playing")
            compare(pin.iconRotation, 0)
            verify(!pin.checked && badge.visible)
            mouseClick(pin)
            compare(bar.stayOnTop, "always")
            verify(pin.checked && !badge.visible)
            mouseClick(pin)
            compare(bar.stayOnTop, "never")
            // The tip stays hidden after a click, not covering the message.
            verify(pin.tipDismissed)
        }

        function test_zzPinScreenshots() {
            if (fixture.shotsDir.length === 0)
                skip("set OL_QML_SHOTS to save screenshots")
            const pin = findChild(bar, "pinButton")
            for (const mode of ["never", "playing", "always"]) {
                testActions.trigger("settings.set", { key: "interface.stayOnTop", value: mode })
                waitForRendering(bar)
                grabImage(root).save(fixture.shotsDir + "/pin-" + mode + ".png")
            }
            testActions.trigger("settings.set", { key: "interface.stayOnTop", value: "never" })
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
