// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "history_store.h"

#include <QFile>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QTest>

using namespace ol;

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

    void lastOpenedIsTheNewestThatStillExists()
    {
        QTemporaryDir dir;
        const QString a = dir.filePath(QStringLiteral("a.mkv"));
        const QString b = dir.filePath(QStringLiteral("b.mkv"));
        for (const QString &p : {a, b}) {
            QFile f(p);
            QVERIFY(f.open(QIODevice::WriteOnly));
        }
        HistoryStore store(QStringLiteral(":memory:"));
        QVERIFY(!await(store.lastOpened()).value().has_value()); // empty history
        QVERIFY(await(store.recordOpened(kEpisode, a, {})));
        QVERIFY(await(store.recordOpened(kOther, b, {})));
        QCOMPARE(await(store.lastOpened()).value().value(), b);
        QVERIFY(QFile::remove(b));
        QVERIFY(!await(store.lastOpened()).value().has_value()); // gone: nothing, not a broken open
    }

    void migratesFromVersion1()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("old.sqlite"));
        {
            QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("v1"));
            db.setDatabaseName(path);
            QVERIFY(db.open());
            for (const char *sql : {
                     "CREATE TABLE media (id INTEGER PRIMARY KEY, hash TEXT NOT NULL UNIQUE, size INTEGER NOT NULL,"
                     " last_location TEXT NOT NULL, title TEXT NOT NULL DEFAULT '')",
                     "CREATE TABLE playback_state (media_id INTEGER PRIMARY KEY, position REAL NOT NULL,"
                     " duration REAL NOT NULL, aid INTEGER NOT NULL, sid INTEGER NOT NULL, sub_delay REAL NOT NULL,"
                     " updated_at INTEGER NOT NULL)",
                     "CREATE TABLE history (id INTEGER PRIMARY KEY, media_id INTEGER NOT NULL, opened_at INTEGER NOT NULL)",
                     "INSERT INTO media VALUES (1, '8e245d9679d31e12', 12909756, '/a.mkv', '')",
                     "INSERT INTO playback_state VALUES (1, 300.0, 1400.0, 2, 1, 0.5, 1797000000)",
                     "PRAGMA user_version = 1"}) {
                QSqlQuery q(db);
                QVERIFY2(q.exec(QString::fromLatin1(sql)), sql);
            }
            db.close();
        }
        QSqlDatabase::removeDatabase(QStringLiteral("v1"));

        HistoryStore store(path);
        QCOMPARE(await(store.schemaVersion()).value(), 2);
        const auto m = await(store.memory(kEpisode)).value();
        QVERIFY(m.has_value());
        QCOMPARE(m->position, 300.0); // kept across the migration
        QVERIFY(m->subtitleFile.isEmpty());
        PlaybackMemory withFile = *m;
        withFile.subtitleFile = QStringLiteral("/subs/a.spa.srt");
        QVERIFY(await(store.saveMemory(kEpisode, withFile)));
        QCOMPARE(await(store.memory(kEpisode)).value()->subtitleFile, QStringLiteral("/subs/a.spa.srt"));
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
