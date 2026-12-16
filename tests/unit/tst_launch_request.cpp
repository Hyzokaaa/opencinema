// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "action_registry.h"
#include "history_store.h"
#include "last_session.h"
#include "launch_request.h"
#include "settings_store.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace ol;

class TestLaunchRequest : public QObject
{
    Q_OBJECT

private:
    QStringList m_triggered;
    QVariant m_opened;
    ActionRegistry m_registry;

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(m_registry.add({QStringLiteral("file.open"), QStringLiteral("Open"), [this](const QVariant &arg) {
                                    m_triggered << QStringLiteral("file.open");
                                    m_opened = arg;
                                }, {}}));
        QVERIFY(m_registry.add({QStringLiteral("file.openDialog"), QStringLiteral("Open file"),
                                [this](const QVariant &) { m_triggered << QStringLiteral("file.openDialog"); }, {}}));
    }
    void init()
    {
        m_triggered.clear();
        m_opened = {};
    }

    void travelsAsAMap()
    {
        LaunchRequest r;
        r.file = QUrl::fromLocalFile(QStringLiteral("/videos/Episode 3.mkv"));
        QCOMPARE(LaunchRequest::fromMap(r.toMap()), r);
        LaunchRequest resume;
        resume.resume = true;
        QCOMPARE(LaunchRequest::fromMap(resume.toMap()), resume);
        QVERIFY(LaunchRequest::fromMap({}).isEmpty());
    }

    void opensTheFile()
    {
        HistoryStore history(QStringLiteral(":memory:"));
        SettingsStore settings;
        LastSession session(&history, &settings, &m_registry);
        LaunchRequest r;
        r.file = QUrl::fromLocalFile(QStringLiteral("/videos/ep.mkv"));
        r.askForFile = true; // a file wins
        carryOut(r, m_registry, session);
        QCOMPARE(m_triggered, QStringList{QStringLiteral("file.open")});
        QCOMPARE(m_opened.toUrl(), r.file);
    }

    void asksForAFile()
    {
        HistoryStore history(QStringLiteral(":memory:"));
        SettingsStore settings;
        LastSession session(&history, &settings, &m_registry);
        LaunchRequest r;
        r.askForFile = true;
        carryOut(r, m_registry, session);
        QCOMPARE(m_triggered, QStringList{QStringLiteral("file.openDialog")});
    }

    void continuesTheLastVideo()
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
        LaunchRequest r;
        r.resume = true;
        carryOut(r, m_registry, session);
        QVERIFY(done.wait());
        QCOMPARE(m_opened.toMap().value(QStringLiteral("location")).toString(), path);
    }

    void emptyDoesNothing()
    {
        HistoryStore history(QStringLiteral(":memory:"));
        SettingsStore settings;
        LastSession session(&history, &settings, &m_registry);
        carryOut(LaunchRequest{}, m_registry, session);
        QVERIFY(m_triggered.isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestLaunchRequest)
#include "tst_launch_request.moc"
