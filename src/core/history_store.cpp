// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "history_store.h"

#include <QDir>
#include <QFileInfo>
#include <QLoggingCategory>
#include <QPromise>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>
#include <QVariant>

#include <memory>

Q_LOGGING_CATEGORY(lcHistory, "ol.history")

namespace ol {

namespace {

// Migration N takes the database from version N-1 to N. Never edit a
// released entry: append a new one.
const QList<QStringList> kMigrations{
    // 1: media identity, playback memory, open history.
    {
        QStringLiteral("CREATE TABLE media ("
                       " id INTEGER PRIMARY KEY,"
                       " hash TEXT NOT NULL UNIQUE,"
                       " size INTEGER NOT NULL,"
                       " last_location TEXT NOT NULL,"
                       " title TEXT NOT NULL DEFAULT '')"),
        QStringLiteral("CREATE TABLE playback_state ("
                       " media_id INTEGER PRIMARY KEY REFERENCES media(id) ON DELETE CASCADE,"
                       " position REAL NOT NULL,"
                       " duration REAL NOT NULL,"
                       " aid INTEGER NOT NULL,"
                       " sid INTEGER NOT NULL,"
                       " sub_delay REAL NOT NULL,"
                       " updated_at INTEGER NOT NULL)"),
        QStringLiteral("CREATE TABLE history ("
                       " id INTEGER PRIMARY KEY,"
                       " media_id INTEGER NOT NULL REFERENCES media(id) ON DELETE CASCADE,"
                       " opened_at INTEGER NOT NULL)"),
        QStringLiteral("CREATE INDEX history_opened ON history(opened_at)"),
    },
    // 2: an external subtitle file (downloaded, loaded by hand) is not part
    // of the video: remember its path to load it again.
    {
        QStringLiteral("ALTER TABLE playback_state ADD COLUMN sub_file TEXT NOT NULL DEFAULT ''"),
    },
};

Result<void> exec(QSqlQuery &q)
{
    if (!q.exec())
        return fail(Error::Code::Engine, q.lastError().text());
    return {};
}

Result<void> exec(const QSqlDatabase &db, const QString &sql)
{
    QSqlQuery q(db);
    if (!q.exec(sql))
        return fail(Error::Code::Engine, QStringLiteral("%1: %2").arg(sql.left(60), q.lastError().text()));
    return {};
}

Result<int> userVersion(const QSqlDatabase &db)
{
    QSqlQuery q(db);
    if (!q.exec(QStringLiteral("PRAGMA user_version")) || !q.next())
        return fail(Error::Code::Engine, q.lastError().text());
    return q.value(0).toInt();
}

Result<void> migrate(QSqlDatabase &db)
{
    auto version = userVersion(db);
    if (!version)
        return std::unexpected(version.error());
    if (*version > HistoryStore::kSchemaVersion)
        return fail(Error::Code::Unsupported, QStringLiteral("history database is from a newer version"));
    for (int v = *version; v < HistoryStore::kSchemaVersion; ++v) {
        if (!db.transaction())
            return fail(Error::Code::Engine, db.lastError().text());
        for (const QString &sql : kMigrations.at(v)) {
            if (auto r = exec(db, sql); !r) {
                db.rollback();
                return r;
            }
        }
        if (auto r = exec(db, QStringLiteral("PRAGMA user_version = %1").arg(v + 1)); !r) {
            db.rollback();
            return r;
        }
        if (!db.commit())
            return fail(Error::Code::Engine, db.lastError().text());
        qCInfo(lcHistory) << "history schema migrated to" << v + 1;
    }
    return {};
}

// The connection for this thread, opened and migrated on first use.
Result<QSqlDatabase> open(const QString &connection, const QString &path)
{
    if (QSqlDatabase::contains(connection)) {
        QSqlDatabase db = QSqlDatabase::database(connection, false);
        if (db.isOpen())
            return db;
    }
    QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connection);
    if (path != QLatin1String(":memory:"))
        QDir().mkpath(QFileInfo(path).absolutePath());
    db.setDatabaseName(path);
    if (!db.open())
        return fail(Error::Code::Engine, QStringLiteral("cannot open %1: %2").arg(path, db.lastError().text()));
    for (const char *pragma : {"PRAGMA journal_mode = WAL", "PRAGMA synchronous = NORMAL", "PRAGMA foreign_keys = ON"})
        if (auto r = exec(db, QString::fromLatin1(pragma)); !r)
            return std::unexpected(r.error());
    if (auto r = migrate(db); !r) {
        db.close();
        return std::unexpected(r.error());
    }
    return db;
}

Result<qint64> mediaId(QSqlDatabase &db, const MediaKey &key, const QString &location, const QString &title)
{
    QSqlQuery q(db);
    q.prepare(QStringLiteral("INSERT INTO media(hash, size, last_location, title) VALUES(?, ?, ?, ?)"
                             " ON CONFLICT(hash) DO UPDATE SET"
                             "  last_location = CASE WHEN excluded.last_location <> '' THEN excluded.last_location"
                             "                       ELSE last_location END,"
                             "  title = CASE WHEN excluded.title <> '' THEN excluded.title ELSE title END"));
    q.addBindValue(key.hash);
    q.addBindValue(key.size);
    // A null QString binds as SQL NULL; these columns want ''.
    q.addBindValue(location.isNull() ? QStringLiteral("") : location);
    q.addBindValue(title.isNull() ? QStringLiteral("") : title);
    if (auto r = exec(q); !r)
        return std::unexpected(r.error());
    QSqlQuery id(db);
    id.prepare(QStringLiteral("SELECT id FROM media WHERE hash = ?"));
    id.addBindValue(key.hash);
    if (!id.exec() || !id.next())
        return fail(Error::Code::Engine, id.lastError().text());
    return id.value(0).toLongLong();
}

} // namespace

HistoryStore::HistoryStore(QString path, QObject *parent)
    : QObject(parent)
    , m_path(std::move(path))
    , m_connection(QStringLiteral("ol-history-") + QUuid::createUuid().toString(QUuid::WithoutBraces))
{
    m_pool.setMaxThreadCount(1);
    m_pool.setExpiryTimeout(-1); // the thread, and its connection, live as long as the store
}

HistoryStore::~HistoryStore()
{
    const QString connection = m_connection;
    m_pool.start([connection] {
        if (QSqlDatabase::contains(connection)) {
            QSqlDatabase::database(connection, false).close();
            QSqlDatabase::removeDatabase(connection);
        }
    });
    m_pool.waitForDone();
}

template<typename T, typename F>
QFuture<Result<T>> HistoryStore::run(F &&work)
{
    auto promise = std::make_shared<QPromise<Result<T>>>();
    QFuture<Result<T>> future = promise->future();
    promise->start();
    m_pool.start([promise, connection = m_connection, path = m_path, work = std::forward<F>(work)]() mutable {
        auto db = open(connection, path);
        if (!db) {
            qCWarning(lcHistory).noquote() << db.error().message;
            promise->addResult(std::unexpected(db.error()));
        } else {
            promise->addResult(work(*db));
        }
        promise->finish();
    });
    return future;
}

QFuture<Result<void>> HistoryStore::recordOpened(const MediaKey &key, const QString &location, const QString &title)
{
    auto done = run<void>([key, location, title](QSqlDatabase &db) -> Result<void> {
        auto id = mediaId(db, key, location, title);
        if (!id)
            return std::unexpected(id.error());
        QSqlQuery q(db);
        q.prepare(QStringLiteral("INSERT INTO history(media_id, opened_at) VALUES(?, ?)"));
        q.addBindValue(*id);
        q.addBindValue(QDateTime::currentSecsSinceEpoch());
        return exec(q);
    });
    done.then(this, [this](const Result<void> &) { Q_EMIT historyChanged(); });
    return done;
}

QFuture<Result<void>> HistoryStore::saveMemory(const MediaKey &key, const PlaybackMemory &memory)
{
    return run<void>([key, memory](QSqlDatabase &db) -> Result<void> {
        auto id = mediaId(db, key, {}, {});
        if (!id)
            return std::unexpected(id.error());
        QSqlQuery q(db);
        q.prepare(QStringLiteral("INSERT OR REPLACE INTO playback_state"
                                 "(media_id, position, duration, aid, sid, sub_file, sub_delay, updated_at)"
                                 " VALUES(?, ?, ?, ?, ?, ?, ?, ?)"));
        q.addBindValue(*id);
        q.addBindValue(memory.position);
        q.addBindValue(memory.duration);
        q.addBindValue(memory.audioId);
        q.addBindValue(memory.subtitleId);
        q.addBindValue(memory.subtitleFile.isNull() ? QStringLiteral("") : memory.subtitleFile);
        q.addBindValue(memory.subtitleDelay);
        q.addBindValue((memory.updatedAt.isValid() ? memory.updatedAt : QDateTime::currentDateTimeUtc()).toSecsSinceEpoch());
        return exec(q);
    });
}

QFuture<Result<std::optional<PlaybackMemory>>> HistoryStore::memory(const MediaKey &key)
{
    return run<std::optional<PlaybackMemory>>([key](QSqlDatabase &db) -> Result<std::optional<PlaybackMemory>> {
        QSqlQuery q(db);
        q.prepare(QStringLiteral("SELECT p.position, p.duration, p.aid, p.sid, p.sub_delay, p.updated_at, p.sub_file"
                                 " FROM playback_state p JOIN media m ON m.id = p.media_id WHERE m.hash = ?"));
        q.addBindValue(key.hash);
        if (auto r = exec(q); !r)
            return std::unexpected(r.error());
        if (!q.next())
            return std::optional<PlaybackMemory>();
        PlaybackMemory m;
        m.position = q.value(0).toDouble();
        m.duration = q.value(1).toDouble();
        m.audioId = q.value(2).toInt();
        m.subtitleId = q.value(3).toInt();
        m.subtitleDelay = q.value(4).toDouble();
        m.updatedAt = QDateTime::fromSecsSinceEpoch(q.value(5).toLongLong(), QTimeZone::UTC);
        m.subtitleFile = q.value(6).toString();
        return std::optional<PlaybackMemory>(m);
    });
}

QFuture<Result<std::optional<QString>>> HistoryStore::lastOpened()
{
    return run<std::optional<QString>>([](QSqlDatabase &db) -> Result<std::optional<QString>> {
        QSqlQuery q(db);
        q.prepare(QStringLiteral("SELECT m.last_location FROM history h JOIN media m ON m.id = h.media_id"
                                 " ORDER BY h.opened_at DESC, h.id DESC LIMIT 1"));
        if (auto r = exec(q); !r)
            return std::unexpected(r.error());
        if (!q.next())
            return std::optional<QString>();
        const QString location = q.value(0).toString();
        // Checked here, on the database thread: the GUI thread never stats files.
        if (location.isEmpty() || (!location.contains(QLatin1String("://")) && !QFileInfo::exists(location)))
            return std::optional<QString>();
        return std::optional<QString>(location);
    });
}

QFuture<Result<QList<RecentMedia>>> HistoryStore::recent(int limit)
{
    return run<QList<RecentMedia>>([limit](QSqlDatabase &db) -> Result<QList<RecentMedia>> {
        QSqlQuery q(db);
        q.prepare(QStringLiteral("SELECT m.last_location, m.title, COALESCE(p.position, 0), COALESCE(p.duration, 0)"
                                 " FROM media m"
                                 " JOIN (SELECT media_id, MAX(id) AS last FROM history GROUP BY media_id) h"
                                 "   ON h.media_id = m.id"
                                 " LEFT JOIN playback_state p ON p.media_id = m.id"
                                 " ORDER BY h.last DESC"));
        if (auto r = exec(q); !r)
            return std::unexpected(r.error());
        QList<RecentMedia> out;
        while (out.size() < limit && q.next()) {
            RecentMedia item{q.value(0).toString(), q.value(1).toString(), q.value(2).toDouble(), q.value(3).toDouble()};
            // Files that moved or were deleted are left out (checked here,
            // on the database thread: the GUI thread never stats files).
            if (item.location.isEmpty()
                || (!item.location.contains(QLatin1String("://")) && !QFileInfo::exists(item.location)))
                continue;
            out << item;
        }
        return out;
    });
}

QFuture<Result<void>> HistoryStore::clearHistory()
{
    auto done = run<void>([](QSqlDatabase &db) -> Result<void> {
        QSqlQuery q(db);
        q.prepare(QStringLiteral("DELETE FROM history"));
        return exec(q);
    });
    done.then(this, [this](const Result<void> &) { Q_EMIT historyChanged(); });
    return done;
}

QFuture<Result<int>> HistoryStore::schemaVersion()
{
    return run<int>([](QSqlDatabase &db) { return userVersion(db); });
}

} // namespace ol
