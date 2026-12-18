// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "action_registry.h"
#include "fake_player_backend.h"
#include "folder_playlist.h"
#include "osd.h"
#include "playback_actions.h"
#include "player_state.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace ol;

class TestFolderPlaylist : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_dir;
    std::unique_ptr<FakePlayerBackend> m_backend;
    std::unique_ptr<Osd> m_osd;
    std::unique_ptr<ActionRegistry> m_registry;
    std::unique_ptr<PlaybackActions> m_playback;
    std::unique_ptr<FolderPlaylist> m_playlist;

    QString path(const QString &name) const { return QDir(m_dir.path()).absoluteFilePath(name); }
    bool trigger(const char *id, const QVariant &arg = {})
    {
        return m_registry->trigger(QString::fromLatin1(id), arg).has_value();
    }
    void openAndScan(const QString &name)
    {
        m_backend->load(MediaSource{path(name)});
        QTRY_VERIFY(m_playlist->currentIndex() >= 0);
    }

private Q_SLOTS:
    void initTestCase()
    {
        for (const char *name : {"Show - 10.mkv", "Show - 2.mkv", "Show - 1.mkv", "notes.txt", "Show - 3.MP4",
                                 "Show - 1.es.srt", "cover.jpg"}) {
            QFile f(path(QString::fromLatin1(name)));
            QVERIFY(f.open(QIODevice::WriteOnly));
        }
        QDir(m_dir.path()).mkdir(QStringLiteral("extras.mkv")); // a folder, not a file
    }

    void init()
    {
        m_backend = std::make_unique<FakePlayerBackend>();
        m_osd = std::make_unique<Osd>();
        m_registry = std::make_unique<ActionRegistry>();
        m_playback = std::make_unique<PlaybackActions>(m_backend.get(), m_osd.get());
        m_playlist = std::make_unique<FolderPlaylist>(m_backend.get(), m_registry.get());
        QVERIFY(m_playback->registerInto(*m_registry));
        QVERIFY(m_playlist->registerInto(*m_registry));
    }

    void cleanup()
    {
        m_playlist.reset();
        m_playback.reset();
        m_registry.reset();
        m_backend.reset();
    }

    void videoFilesOnly()
    {
        QVERIFY(FolderPlaylist::isVideoFile(QStringLiteral("a.MKV")));
        QVERIFY(!FolderPlaylist::isVideoFile(QStringLiteral("a.srt")));
        QVERIFY(!FolderPlaylist::isVideoFile(QStringLiteral(".mkv")));
    }

    void naturalCompare()
    {
        const auto less = [](const char *a, const char *b) {
            return FolderPlaylist::naturalCompare(QString::fromLatin1(a), QString::fromLatin1(b)) < 0;
        };
        QVERIFY(less("Ep 2", "Ep 10"));
        QVERIFY(less("ep 2", "Ep 3"));
        QVERIFY(less("S01E09", "S01E10"));
        QVERIFY(less("S1E10", "S02E01"));
        QVERIFY(less("Ep 02", "Ep 3"));
        QVERIFY(less("Movie", "Movie 2"));
        QCOMPARE(FolderPlaylist::naturalCompare(u"Ep 007", u"ep 7"), 0);
    }

    void plainPathsAreNotPortalPaths()
    {
        QVERIFY(FolderPlaylist::portalHostPath(path(QStringLiteral("Ep 1.mkv"))).isEmpty());
        QVERIFY(FolderPlaylist::portalHostPath(QStringLiteral("/run/user/1000/doc/missing/x.mkv")).isEmpty());
    }

    void listsTheFolderInNaturalOrder()
    {
        openAndScan(QStringLiteral("Show - 2.mkv"));
        const QStringList expected{path(QStringLiteral("Show - 1.mkv")), path(QStringLiteral("Show - 2.mkv")),
                                   path(QStringLiteral("Show - 3.MP4")), path(QStringLiteral("Show - 10.mkv"))};
        QCOMPARE(m_playlist->items(), expected);
        QCOMPARE(m_playlist->currentIndex(), 1);
    }

    void nextAndPrevious()
    {
        openAndScan(QStringLiteral("Show - 1.mkv"));
        QVERIFY(!trigger("playlist.previous")); // disabled at the start
        QVERIFY(trigger("playlist.next"));
        QCOMPARE(m_backend->state()->mediaTitle(), QStringLiteral("Show - 2.mkv"));
        QTRY_COMPARE(m_playlist->currentIndex(), 1);
        QVERIFY(trigger("playlist.previous"));
        QTRY_COMPARE(m_playlist->currentIndex(), 0);
    }

    void lastFileHasNoNext()
    {
        openAndScan(QStringLiteral("Show - 10.mkv"));
        QCOMPARE(m_playlist->currentIndex(), 3);
        QVERIFY(!trigger("playlist.next"));
    }

    void endOfFileAdvances()
    {
        openAndScan(QStringLiteral("Show - 3.MP4"));
        m_backend->advance(FakePlayerBackend::kDuration);
        QTRY_COMPARE(m_backend->state()->mediaTitle(), QStringLiteral("Show - 10.mkv"));
        QTRY_COMPARE(m_playlist->currentIndex(), 3);
        // At the last file the end just stays there.
        m_backend->advance(FakePlayerBackend::kDuration);
        QCOMPARE(m_backend->state()->mediaTitle(), QStringLiteral("Show - 10.mkv"));
    }

    void seekingPastTheEndAdvancesEvenWhenPaused()
    {
        // Right arrow a few seconds before the end, paused.
        openAndScan(QStringLiteral("Show - 1.mkv"));
        m_backend->setPaused(true);
        m_backend->seek(FakePlayerBackend::kDuration - 2, SeekMode::Absolute);
        QCOMPARE(m_backend->state()->mediaTitle(), QStringLiteral("Show - 1.mkv"));
        m_backend->seek(5, SeekMode::Relative);
        QTRY_COMPARE(m_backend->state()->mediaTitle(), QStringLiteral("Show - 2.mkv"));
        QTRY_COMPARE(m_playlist->currentIndex(), 1);
    }

    void playByIndex()
    {
        openAndScan(QStringLiteral("Show - 1.mkv"));
        QVERIFY(trigger("playlist.play", 2));
        QTRY_COMPARE(m_playlist->currentIndex(), 2);
    }

    void stoppingKeepsTheList()
    {
        openAndScan(QStringLiteral("Show - 1.mkv"));
        m_backend->stop();
        QCOMPARE(m_playlist->currentIndex(), -1);
        QCOMPARE(m_playlist->items().size(), 4);
        QVERIFY(trigger("playlist.play", 0));
        QTRY_COMPARE(m_playlist->currentIndex(), 0);
    }
};

QTEST_GUILESS_MAIN(TestFolderPlaylist)
#include "tst_folder_playlist.moc"
