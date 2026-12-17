// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "keymap.h"

#include <QTest>

using namespace ol;

class TestKeymap : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void modifiersAreDistinct()
    {
        const Keymap m = Keymap::defaults();
        const auto plain = m.lookup(InputChord::keyPress(Qt::Key_Right));
        const auto shifted = m.lookup(InputChord::keyPress(Qt::Key_Right, Qt::ShiftModifier));

        QVERIFY(plain && shifted);
        QCOMPARE(plain->actionId, QStringLiteral("playback.seek"));
        QCOMPARE(plain->arg.toDouble(), 5.0);
        QCOMPARE(shifted->arg.toDouble(), 60.0);
        QVERIFY(!m.lookup(InputChord::keyPress(Qt::Key_Right, Qt::ControlModifier)));
    }

    void mouseInputIsBound()
    {
        const Keymap m = Keymap::defaults();
        QCOMPARE(m.lookup(InputChord::of(InputChord::Kind::WheelUp))->arg.toDouble(), 5.0);
        QCOMPARE(m.lookup(InputChord::of(InputChord::Kind::WheelDown))->arg.toDouble(), -5.0);
        QCOMPARE(m.lookup(InputChord::of(InputChord::Kind::DoubleClick))->actionId,
                 QStringLiteral("playback.activate"));
        QCOMPARE(m.lookup(InputChord::of(InputChord::Kind::MiddleClick))->actionId,
                 QStringLiteral("view.toggleFullscreen"));
    }

    void pageKeysWalkTheFolder()
    {
        const Keymap m = Keymap::defaults();
        QCOMPARE(m.lookup(InputChord::keyPress(Qt::Key_PageUp))->actionId, QStringLiteral("playlist.previous"));
        QCOMPARE(m.lookup(InputChord::keyPress(Qt::Key_PageDown))->actionId, QStringLiteral("playlist.next"));
    }

    void bindReplacesAndUnbindRemoves()
    {
        Keymap m;
        const auto chord = InputChord::keyPress(Qt::Key_X);
        m.bind(chord, {QStringLiteral("one"), {}});
        m.bind(chord, {QStringLiteral("two"), {}});
        QCOMPARE(m.lookup(chord)->actionId, QStringLiteral("two"));

        m.unbind(chord);
        QVERIFY(!m.lookup(chord));
    }

    void bindingsForAction()
    {
        const Keymap m = Keymap::defaults();
        // f, Return, Enter and middle click (double click plays and pauses).
        QCOMPARE(m.bindingsFor(QStringLiteral("view.toggleFullscreen")).size(), 4);
        QVERIFY(m.bindingsFor(QStringLiteral("does.not.exist")).isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestKeymap)
#include "tst_keymap.moc"
