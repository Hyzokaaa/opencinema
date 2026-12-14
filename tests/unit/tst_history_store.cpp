// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "history_store.h"

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QTest>

using namespace oc;

namespace {

template<typename T>
T await(QFuture<T> future)
{
    future.waitForFinished();
    return future.result();
}

const MediaKey kEpisode{QStringLiteral("8e245d9679d31e12"), 12909756};
const MediaKey kOther{QStringLiteral("0123456789abcdef"), 1000000};

PlaybackMemory sample()
{
    PlaybackMemory m;
    m.position = 754.5;
    m.duration = 1432.0;
    m.audioId = 2;
    m.subtitleId = -1;
    m.subtitleDelay = 0.35;
    m.updatedAt = QDateTime::fromSecsSinceEpoch(1797000000, QTimeZone::UTC);
    return m;
}

} // namespace

class TestHistoryStore : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void migratesFreshDatabase()
    {
        HistoryStore store(QStringLiteral(":memory:"));
        QCOMPARE(await(store.schemaVersion()).value(), HistoryStore::kSchemaVersion);
    }

    void unknownMediaHasNoMemory()
    {
        HistoryStore store(QStringLiteral(":memory:"));
        const auto m = await(store.memory(kEpisode));
        QVERIFY(m);
        QVERIFY(!m->has_value());
    }

    void savesAndReadsMemory()
    {
        HistoryStore store(QStringLiteral(":memory:"));
        QVERIFY(await(store.saveMemory(kEpisode, sample())));
        const auto m = await(store.memory(kEpisode));
        QVERIFY(m && m->has_value());
        QCOMPARE(**m, sample());
        QVERIFY(!await(store.memory(kOther)).value().has_value());
    }

    void laterSaveReplacesEarlier()
    {
        HistoryStore store(QStringLiteral(":memory:"));
        store.saveMemory(kEpisode, sample());
        PlaybackMemory newer = sample();
        newer.position = 900.0;
        // Calls run in order: no need to wait for the first one.
        QVERIFY(await(store.saveMemory(kEpisode, newer)));
        QCOMPARE(await(store.memory(kEpisode)).value()->position, 900.0);
    }

    void recordOpenedKeepsLatestLocation()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("history.sqlite"));
        {
            HistoryStore store(path);
            QVERIFY(await(store.recordOpened(kEpisode, QStringLiteral("/a/ep01.mkv"), QStringLiteral("Ep 1"))));
            QVERIFY(await(store.saveMemory(kEpisode, sample())));
            QVERIFY(await(store.recordOpened(kEpisode, QStringLiteral("/b/renamed.mkv"), QString())));
        }
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("check"));
        db.setDatabaseName(path);
        QVERIFY(db.open());
        {
            QSqlQuery q(QStringLiteral("SELECT last_location, title FROM media"), db);
            QVERIFY(q.next());
            QCOMPARE(q.value(0).toString(), QStringLiteral("/b/renamed.mkv"));
            QCOMPARE(q.value(1).toString(), QStringLiteral("Ep 1"));
            QVERIFY(!q.next());
            QSqlQuery h(QStringLiteral("SELECT COUNT(*) FROM history"), db);
            QVERIFY(h.next());
            QCOMPARE(h.value(0).toInt(), 2);
        }
        db.close();
        db = QSqlDatabase();
        QSqlDatabase::removeDatabase(QStringLiteral("check"));
    }

    void persistsAcrossReopen()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("nested/history.sqlite"));
        {
            HistoryStore store(path);
            QVERIFY(await(store.saveMemory(kEpisode, sample())));
        }
        HistoryStore again(path);
        QCOMPARE(await(again.memory(kEpisode)).value().value(), sample());
        QCOMPARE(await(again.schemaVersion()).value(), HistoryStore::kSchemaVersion);
    }

    void refusesNewerSchema()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("history.sqlite"));
        {
            QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("future"));
            db.setDatabaseName(path);
            QVERIFY(db.open());
            QSqlQuery(QStringLiteral("PRAGMA user_version = 99"), db);
            db.close();
        }
        QSqlDatabase::removeDatabase(QStringLiteral("future"));
        HistoryStore store(path);
        QCOMPARE(await(store.memory(kEpisode)).error().code, Error::Code::Unsupported);
    }
};

QTEST_GUILESS_MAIN(TestHistoryStore)
#include "tst_history_store.moc"
