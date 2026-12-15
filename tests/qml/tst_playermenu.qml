// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtTest
import OpenLumiere.Ui
import OpenLumiere.Vm

Item {
    id: root
    width: 900
    height: 640

    Component {
        id: menuComponent
        PlayerMenu {
            actions: testActions
            player: testPlayer
            shell: testShell
        }
    }

    TestCase {
        name: "PlayerMenu"
        when: windowShown

        property var menu

        function init() {
            fixture.reset()
            menu = createTemporaryObject(menuComponent, root)
            verify(menu)
        }

        function subMenu(title) {
            for (let i = 0; i < menu.count; ++i) {
                const item = menu.itemAt(i)
                if (item && item.subMenu && item.subMenu.title === title)
                    return item.subMenu
            }
            return null
        }

        function itemLabels(m) {
            const out = []
            for (let i = 0; i < m.count; ++i) {
                const item = m.itemAt(i)
                if (item && item.text !== undefined && item.text.length > 0)
                    out.push(item.text)
            }
            return out
        }

        function test_subtitleMenuListsTracksAndDelay() {
            const subs = subMenu("Subtitles")
            verify(subs)
            const labels = itemLabels(subs)
            compare(labels.slice(0, 3), ["Off", "Spanish", "English"])
            verify(labels.indexOf("Show 0.1 s earlier") >= 0)
            verify(labels.indexOf("Show 0.1 s later") >= 0)
        }

        function test_shortcutsAreShown() {
            const subs = subMenu("Subtitles")
            let earlier = null
            for (let i = 0; i < subs.count; ++i)
                if (subs.itemAt(i).text === "Show 0.1 s earlier")
                    earlier = subs.itemAt(i)
            verify(earlier)
            compare(earlier.shortcutText, "Z")
        }

        function test_triggeringAnItemRunsTheAction() {
            const subs = subMenu("Subtitles")
            for (let i = 0; i < subs.count; ++i)
                if (subs.itemAt(i).text === "Show 0.1 s later")
                    subs.itemAt(i).triggered()
            fuzzyCompare(testPlayer.subtitleDelay, 0.1, 0.0001)
            testActions.trigger("subtitles.delayReset")
        }

        function test_tracksFollowTheFile() {
            fixture.unload()
            compare(itemLabels(subMenu("Audio")).length, 3) // volume up, down, mute
        }

        function test_zzScreenshot() {
            if (fixture.shotsDir.length === 0)
                skip("OL_QML_SHOTS not set")
            menu.popup(root, 40, 40)
            tryVerify(() => menu.opened)
            const subs = subMenu("Subtitles")
            subs.popup(root, 300, 120)
            tryVerify(() => subs.opened)
            wait(100)
            grabImage(root).save(fixture.shotsDir + "/menu.png")
            subs.close()
            menu.close()
        }
    }
}
