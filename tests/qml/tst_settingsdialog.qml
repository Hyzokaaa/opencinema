// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls.Basic
import QtTest
import OpenCinema.Ui
import OpenCinema.Vm

Item {
    id: root
    width: 900
    height: 600

    SettingsDialog {
        id: dialog
        parent: Overlay.overlay
        settings: testSettings
        actions: testActions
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
            tryCompare(list, "count", 3) // language, stay on top, title bar
        }

        function test_searchFindsAcrossCategories() {
            const search = findChild(dialog.contentItem, "settingsSearch")
            search.text = "idioma"
            const list = findChild(dialog.contentItem, "settingsList")
            // Interface language and preferred subtitle languages.
            tryCompare(list, "count", 2)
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
                skip("OC_QML_SHOTS not set")
            wait(150)
            grabImage(root).save(fixture.shotsDir + "/options.png")
            findChild(dialog.contentItem, "settingsSearch").text = "bateria"
            wait(150)
            grabImage(root).save(fixture.shotsDir + "/options-search.png")
        }
    }
}
