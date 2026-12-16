// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "action_registry.h"
#include "fake_taskbar_recent.h"
#include "history_store.h"
#include "recent_files.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace ol;

class TestRecentFiles : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_dir;

    QString touch(int n)
    {
        const QString path = m_dir.filePath(QStringLiteral("ep%1.mkv").arg(n));
        QFile f(path);
        f.open(QIODevice::WriteOnly);
        return path;
    }

    static MediaKey key(int n) { return MediaKey{QStringLiteral("%1").arg(n, 16, 10, QLatin1Char('0')), n + 1}; }

private Q_SLOTS:
    void followsTheHistory()
    {
        HistoryStore history(QStringLiteral(":memory:"));
        FakeTaskbarRecent taskbar;
        RecentFiles recent(&history, &taskbar);
        QSignalSpy changed(&recent, &RecentFiles::changed);
        recent.refresh();
        QVERIFY(changed.wait());
        QVERIFY(recent.items().isEmpty());
        QCOMPARE(taskbar.lists.size(), 1); // the empty list is given too
        QCOMPARE(taskbar.heading, QStringLiteral("Recent"));

        // Ten files opened: the menu keeps eight, the taskbar four.
        for (int n = 1; n <= 10; ++n)
            history.recordOpened(key(n), touch(n), QStringLiteral("Episode %1").arg(n));
        // Each open refreshes the list: wait for the one after the last.
        QTRY_COMPARE(recent.items().value(0).title, QStringLiteral("Episode 10"));
        QCOMPARE(recent.items().size(), RecentFiles::kMenuCount);
        QTRY_COMPARE(taskbar.lists.last().value(0).title, QStringLiteral("Episode 10"));
        QCOMPARE(taskbar.lists.last().size(), RecentFiles::kTaskbarCount);
    }

    void onlyPositionChangesLeaveTheTaskbarAlone()
    {
        HistoryStore history(QStringLiteral(":memory:"));
        FakeTaskbarRecent taskbar;
        RecentFiles recent(&history, &taskbar);
        history.recordOpened(key(1), touch(1), QStringLiteral("Episode 1"));
        QTRY_COMPARE(recent.items().size(), 1);
        const auto given = taskbar.lists.size();
        PlaybackMemory memory;
        memory.position = 300;
        memory.duration = 1400;
        history.saveMemory(key(1), memory);
        history.recordOpened(key(1), touch(1), QStringLiteral("Episode 1")); // same file again
        QTRY_COMPARE(recent.items().first().position, 300.0);
        QCOMPARE(taskbar.lists.size(), given);
    }

    void clearingEmptiesTheList()
    {
        HistoryStore history(QStringLiteral(":memory:"));
        ActionRegistry registry;
        RecentFiles recent(&history, nullptr);
        QVERIFY(recent.registerInto(registry));
        QVERIFY(!registry.info(QStringLiteral("history.clearRecent"))->enabled);
        history.recordOpened(key(1), touch(1), {});
        QTRY_COMPARE(recent.items().size(), 1);
        QVERIFY(registry.info(QStringLiteral("history.clearRecent"))->enabled);
        QVERIFY(registry.trigger(QStringLiteral("history.clearRecent")));
        QTRY_VERIFY(recent.items().isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestRecentFiles)
#include "tst_recent_files.moc"
