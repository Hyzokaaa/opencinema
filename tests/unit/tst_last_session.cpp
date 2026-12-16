// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "action_registry.h"
#include "history_store.h"
#include "last_session.h"
#include "settings_store.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace ol;

class TestLastSession : public QObject
{
    Q_OBJECT

private:
    QVariant m_opened;
    ActionRegistry m_registry;

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(m_registry.add({QStringLiteral("file.open"), QStringLiteral("Open"),
                                [this](const QVariant &arg) { m_opened = arg; }, {}}));
    }
    void init() { m_opened = {}; }

    void opensTheLastFilePaused()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("ep.mkv"));
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        HistoryStore history(QStringLiteral(":memory:"));
        history.recordOpened(MediaKey{QStringLiteral("0123456789abcdef"), 1}, path, {});
        SettingsStore settings;
        LastSession session(&history, &settings, &m_registry);
        QSignalSpy done(&session, &LastSession::finished);
        session.restore();
        QVERIFY(done.wait());
        QVERIFY(done.first().at(0).toBool());
        const QVariantMap arg = m_opened.toMap();
        QCOMPARE(arg.value(QStringLiteral("location")).toString(), path);
        QVERIFY(arg.value(QStringLiteral("paused")).toBool());
    }

    void nothingWhenTurnedOff()
    {
        HistoryStore history(QStringLiteral(":memory:"));
        SettingsStore settings;
        QVERIFY(settings.set(settings::kReopenLast, false));
        LastSession session(&history, &settings, &m_registry);
        QSignalSpy done(&session, &LastSession::finished);
        session.restore();
        QCOMPARE(done.count(), 1);
        QVERIFY(!done.first().at(0).toBool());
        QVERIFY(!m_opened.isValid());
    }

    void continueWatchingPlaysEvenWhenTurnedOff()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("ep.mkv"));
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        HistoryStore history(QStringLiteral(":memory:"));
        history.recordOpened(MediaKey{QStringLiteral("0123456789abcdef"), 1}, path, {});
        SettingsStore settings;
        QVERIFY(settings.set(settings::kReopenLast, false));
        LastSession session(&history, &settings, &m_registry);
        QSignalSpy done(&session, &LastSession::finished);
        session.resume();
        QVERIFY(done.wait());
        QVERIFY(done.first().at(0).toBool());
        const QVariantMap arg = m_opened.toMap();
        QCOMPARE(arg.value(QStringLiteral("location")).toString(), path);
        QVERIFY(!arg.value(QStringLiteral("paused")).toBool());
    }

    void nothingWithAnEmptyHistory()
    {
        HistoryStore history(QStringLiteral(":memory:"));
        SettingsStore settings;
        LastSession session(&history, &settings, &m_registry);
        QSignalSpy done(&session, &LastSession::finished);
        session.restore();
        QVERIFY(done.wait());
        QVERIFY(!done.first().at(0).toBool());
    }
};

QTEST_GUILESS_MAIN(TestLastSession)
#include "tst_last_session.moc"
