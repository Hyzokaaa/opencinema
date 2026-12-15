// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtTest
import "qrc:/qt/qml/OpenLumiere/Ui/Format.js" as Format

TestCase {
    name: "Format"

    function test_time() {
        compare(Format.time(0), "0:00")
        compare(Format.time(75.9), "1:15")
        compare(Format.time(3725), "1:02:05")
        compare(Format.time(-4), "0:00")
        compare(Format.time(NaN), "0:00")
    }

    function test_speed() {
        const c = Qt.locale("C")
        compare(Format.speed(1, c), "1.0")
        compare(Format.speed(1.25, c), "1.25")
        compare(Format.speed(1.5, Qt.locale("es_ES")), "1,5")
    }

    function test_delay() {
        const c = Qt.locale("C")
        compare(Format.delay(0.35, c), "+0.35 s")
        compare(Format.delay(-0.1, c), "-0.10 s")
        compare(Format.delay(0, c), "0.00 s")
    }
}
