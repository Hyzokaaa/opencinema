// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls.Basic
import QtTest
import OpenLumiere.Ui
import OpenLumiere.Vm

Item {
    id: root
    width: 900
    height: 600

    SettingsDialog {
        id: dialog
        parent: Overlay.overlay
        settings: testSettings
        actions: testActions
        updates: testUpdates
    }

    TestCase {
        name: "SettingsDialog"
        when: windowShown

        function init() {
            dialog.category = "interface"
            dialog.open()
            tryVerify(() => dialog.opened)
        }
        function cleanup() {
            dialog.close()
            tryVerify(() => !dialog.visible)
        }

        function test_showsTheCategory() {
            const list = findChild(dialog.contentItem, "settingsList")
            tryCompare(list, "count", 4) // language, stay on top, title bar, single window
        }

        function test_updatesCanBeCheckedFromThere() {
            const list = findChild(dialog.contentItem, "settingsList")
            dialog.category = "updates"
            tryCompare(list, "count", 2) // tell me, experimental versions
            const button = findChild(list.footerItem, "checkUpdatesButton")
            verify(button)
            tryVerify(() => list.footerItem.visible && button.enabled)
            const status = findChild(list.footerItem, "checkUpdatesStatus")
            const before = button.text
            compare(status.text, dialog.updateStatus)
            verify(isNaN(testUpdates.lastChecked))
            mouseClick(button)
            tryVerify(() => !testUpdates.checking && !isNaN(testUpdates.lastChecked))
            compare(button.text, before) // nothing newer: still the check
            verify(button.enabled)
            if (fixture.shotsDir.length > 0)
                grabImage(dialog.contentItem).save(fixture.shotsDir + "/updates.png")

            // Something newer: the button shows it, out of the dialog's way.
            fixture.announceUpdate()
            tryVerify(() => testUpdates.available)
            verify(status.text.indexOf("0.1.0-beta.3") >= 0)
            verify(button.text !== before)
            if (fixture.shotsDir.length > 0)
                grabImage(dialog.contentItem).save(fixture.shotsDir + "/updates-new.png")
            mouseClick(button)
            tryVerify(() => !dialog.visible)
            verify(testUpdates.promptVisible)
            dialog.open()
            tryVerify(() => dialog.opened)
            dialog.category = "interface"
            tryVerify(() => !list.footerItem.visible)
        }

                function test_searchFindsAcrossCategories() {
            const search = findChild(dialog.contentItem, "settingsSearch")
            search.text = "idioma"
            const list = findChild(dialog.contentItem, "settingsList")
            // Interface language and the two subtitle languages.
            tryCompare(list, "count", 3)
        }

        function test_wheelStaysInOpenPopups() {
            // The dialog is open: the wheel scrolls it, not the volume.
            verify(fixture.popupOpen(root))
            dialog.category = "subtitles"
            const combo = findChild(dialog.contentItem, "choiceList")
            tryVerify(() => combo && combo.visible)
            combo.popup.open()
            tryVerify(() => combo.popup.opened)
            verify(fixture.popupOpen(root))
            combo.popup.close()
            dialog.close()
            tryVerify(() => !dialog.visible && !combo.popup.visible)
            tryVerify(() => !fixture.popupOpen(root))
            dialog.category = "interface"
        }

        function test_longListsAreADropDown() {
            dialog.category = "subtitles"
            const combo = findChild(dialog.contentItem, "choiceList")
            tryVerify(() => combo && combo.visible)
            compare(combo.currentText, "Same as the interface")
            combo.currentIndex = 1
            combo.activated(1)
            compare(testSettings.settings("", "subtitles")[0].value, "spa")
            testActions.trigger("settings.set", { key: "subtitles.language", value: "" })
            dialog.category = "interface"
        }

        function test_choosingAChoiceChangesTheSetting() {
            testActions.trigger("settings.set", { key: "ui.language", value: "" })
            compare(dialog.items[0].value, "")
            testActions.trigger("settings.set", { key: "ui.language", value: "es" })
            compare(dialog.items[0].value, "es")
            testActions.trigger("settings.set", { key: "ui.language", value: "" })
        }

        function test_zzScreenshots() {
            if (fixture.shotsDir.length === 0)
                skip("OL_QML_SHOTS not set")
            wait(150)
            grabImage(root).save(fixture.shotsDir + "/options.png")
            findChild(dialog.contentItem, "settingsSearch").text = "bateria"
            wait(150)
            grabImage(root).save(fixture.shotsDir + "/options-search.png")
            findChild(dialog.contentItem, "settingsSearch").text = ""
            dialog.category = "updates"
            wait(150)
            grabImage(root).save(fixture.shotsDir + "/options-updates.png")
            dialog.category = "subtitles"
            wait(150)
            grabImage(root).save(fixture.shotsDir + "/options-subtitles.png")
            const combo = findChild(dialog.contentItem, "choiceList")
            combo.popup.open()
            wait(250)
            grabImage(root).save(fixture.shotsDir + "/options-subtitles-open.png")
            combo.popup.close()
        }
    }
}
