// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

// View-models that are not about playback: input, OSD, shell, actions.

#include "action_registry.h"
#include "actions_vm.h"
#include "input_controller.h"
#include "keymap.h"
#include "osd.h"
#include "osd_vm.h"
#include "shell_vm.h"

#include <QKeyEvent>
#include <QMouseEvent>
#include <QKeySequence>
#include <QSignalSpy>
#include <QTest>
#include <QWheelEvent>

using namespace ol;

class TestUiVm : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void keyEventsBecomeChords()
    {
        QKeyEvent shiftRight(QEvent::KeyPress, Qt::Key_Right, Qt::ShiftModifier | Qt::KeypadModifier);
        const auto chord = InputController::chordFor(&shiftRight);
        QVERIFY(chord);
        // Keypad flag dropped (macOS sets it on arrows).
        QCOMPARE(*chord, InputChord::keyPress(Qt::Key_Right, Qt::ShiftModifier));

        QKeyEvent release(QEvent::KeyRelease, Qt::Key_Right, Qt::NoModifier);
        QVERIFY(!InputController::chordFor(&release));
    }

    void filterTriggersBoundActionsOnly()
    {
        ActionRegistry registry;
        QVariant got;
        QVERIFY(registry.add({QStringLiteral("playback.seek"), {}, [&](const QVariant &a) { got = a; }, {}}));
        const Keymap keymap = Keymap::defaults();
        InputController input(&keymap, &registry);
        QObject target;

        QKeyEvent left(QEvent::KeyPress, Qt::Key_Left, Qt::NoModifier);
        QVERIFY(input.eventFilter(&target, &left));
        QCOMPARE(got.toDouble(), -5.0);

        QKeyEvent unbound(QEvent::KeyPress, Qt::Key_F12, Qt::NoModifier);
        QVERIFY(!input.eventFilter(&target, &unbound));
    }

    void wheelNeedsAFullNotch()
    {
        ActionRegistry registry;
        int steps = 0;
        QVERIFY(registry.add({QStringLiteral("audio.volumeStep"), {}, [&](const QVariant &) { ++steps; }, {}}));
        const Keymap keymap = Keymap::defaults();
        InputController input(&keymap, &registry);
        QObject target;

        const auto wheel = [](int dy) {
            return QWheelEvent(QPointF(), QPointF(), QPoint(), QPoint(0, dy), Qt::NoButton, Qt::NoModifier,
                               Qt::NoScrollPhase, false);
        };
        auto half = wheel(60);
        input.eventFilter(&target, &half);
        QCOMPARE(steps, 0); // touchpad-sized delta
        input.eventFilter(&target, &half);
        QCOMPARE(steps, 1);
    }

    void osdShowsThenHides()
    {
        Osd osd;
        OsdVm vm(&osd, 50);
        osd.show(QStringLiteral("Volume 80%"));
        QVERIFY(vm.visible());
        QCOMPARE(vm.text(), QStringLiteral("Volume 80%"));
        QTRY_VERIFY(!vm.visible());
    }

    void shellActions()
    {
        ActionRegistry registry;
        ShellVm shell;
        QVERIFY(shell.registerInto(registry));

        QVERIFY(!registry.trigger(QStringLiteral("view.exitFullscreen"))); // disabled when windowed
        QVERIFY(registry.trigger(QStringLiteral("view.toggleFullscreen")));
        QVERIFY(shell.fullscreen());
        QVERIFY(registry.trigger(QStringLiteral("view.exitFullscreen")));
        QVERIFY(!shell.fullscreen());

        QVERIFY(registry.trigger(QStringLiteral("view.toggleStats")));
        QVERIFY(shell.statsVisible());

        // Escape: fullscreen → window → minimized.
        QSignalSpy minimize(&shell, &ShellVm::minimizeRequested);
        QVERIFY(registry.trigger(QStringLiteral("view.toggleFullscreen")));
        QVERIFY(registry.trigger(QStringLiteral("view.escape")));
        QVERIFY(!shell.fullscreen());
        QCOMPARE(minimize.count(), 0);
        int pauses = 0;
        QVERIFY(registry.add({QStringLiteral("playback.pause"), QStringLiteral("Pause"),
                              [&](const QVariant &) { ++pauses; }, {}}));
        QVERIFY(registry.trigger(QStringLiteral("view.escape")));
        QCOMPARE(minimize.count(), 1);
        // Minimizing with Escape pauses.
        QCOMPARE(pauses, 1);

        // An open prompt closes first, and nothing else happens.
        bool promptOpen = true;
        QVERIFY(registry.add({QStringLiteral("updates.dismiss"), QStringLiteral("Not now"),
                              [&](const QVariant &) { promptOpen = false; }, [&] { return promptOpen; }}));
        QVERIFY(registry.trigger(QStringLiteral("view.toggleFullscreen")));
        QVERIFY(registry.trigger(QStringLiteral("view.escape")));
        QVERIFY(!promptOpen);
        QVERIFY(shell.fullscreen());
        QVERIFY(registry.trigger(QStringLiteral("view.escape")));
        QVERIFY(!shell.fullscreen());
    }

    void actionsVmReportsState()
    {
        ActionRegistry registry;
        ShellVm shell;
        QVERIFY(shell.registerInto(registry));
        const Keymap keymap = Keymap::defaults();
        ActionsVm vm(&registry, &keymap);

        QVERIFY(!vm.isEnabled(QStringLiteral("view.exitFullscreen")));
        QVERIFY(vm.trigger(QStringLiteral("view.toggleFullscreen")));
        QVERIFY(vm.isEnabled(QStringLiteral("view.exitFullscreen")));
        QVERIFY(!vm.trigger(QStringLiteral("unknown")));
        QCOMPARE(vm.title(QStringLiteral("view.toggleStats")), QStringLiteral("Statistics"));
        // Native text: "Shift+Right" on Linux and Windows, "⇧→" on macOS.
        const auto native = [](QKeyCombination k) { return QKeySequence(k).toString(QKeySequence::NativeText); };
        QCOMPARE(vm.shortcut(QStringLiteral("view.toggleStats")), native(Qt::Key_I));
        QCOMPARE(vm.shortcut(QStringLiteral("playback.seek"), 60.0), native(Qt::ShiftModifier | Qt::Key_Right));
        QVERIFY(vm.shortcut(QStringLiteral("playback.seek"), 60.0) != vm.shortcut(QStringLiteral("playback.seek"), 5.0));
        QVERIFY(vm.shortcut(QStringLiteral("view.closePanel")).isEmpty());
    }

    void panelToggles()
    {
        ActionRegistry registry;
        ShellVm shell;
        QVERIFY(shell.registerInto(registry));
        QSignalSpy changed(&shell, &ShellVm::panelChanged);

        QVERIFY(!registry.trigger(QStringLiteral("view.closePanel"))); // nothing open
        QVERIFY(registry.trigger(QStringLiteral("view.togglePlaylist")));
        QCOMPARE(shell.panel(), ShellVm::Panel::Playlist);
        QVERIFY(registry.trigger(QStringLiteral("view.toggleSubtitlePanel")));
        QCOMPARE(shell.panel(), ShellVm::Panel::Subtitles);
        QVERIFY(registry.trigger(QStringLiteral("view.toggleSubtitlePanel")));
        QCOMPARE(shell.panel(), ShellVm::Panel::None);
        QCOMPARE(changed.count(), 3);
    }

    void dialogsAreRequested()
    {
        ActionRegistry registry;
        ShellVm shell;
        QVERIFY(shell.registerInto(registry));
        QSignalSpy open(&shell, &ShellVm::openFileRequested);
        QSignalSpy subs(&shell, &ShellVm::loadSubtitleRequested);
        QVERIFY(registry.trigger(QStringLiteral("file.openDialog")));
        QVERIFY(registry.trigger(QStringLiteral("subtitles.loadDialog")));
        QCOMPARE(open.count(), 1);
        QCOMPARE(subs.count(), 1);
    }
};

QTEST_GUILESS_MAIN(TestUiVm)
#include "tst_ui_vm.moc"
