// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "fake_player_backend.h"
#include "history_store.h"
#include "media_identifier.h"
#include "osd.h"
#include "player_state.h"
#include "resume_service.h"
#include "settings_store.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <algorithm>
#include <memory>

using namespace ol;

namespace {

QString makeFile(const QTemporaryDir &dir, const QString &name, char fill)
{
    const QString path = dir.filePath(name);
    QFile f(path);
    if (f.open(QIODevice::WriteOnly))
        f.write(QByteArray(200000, fill));
    return path;
}

int selected(const PlayerState &state, TrackType type)
{
    for (const Track &t : state.tracks())
        if (t.type == type && t.selected)
            return t.id;
    return -1;
}

} // namespace

class TestResumeService : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_dir;
    int m_counter = 0;
    std::unique_ptr<FakePlayerBackend> m_backend;
    std::unique_ptr<HistoryStore> m_history;
    std::unique_ptr<MediaIdentifier> m_identifier;
    std::unique_ptr<SettingsStore> m_settings;
    std::unique_ptr<Osd> m_osd;
    std::unique_ptr<ResumeService> m_resume;

    PlayerState &state() { return *m_backend->state(); }

    // Opens a file and waits until its memory has been applied.
    void open(const QString &path)
    {
        QSignalSpy ready(m_resume.get(), &ResumeService::ready);
        m_backend->load(MediaSource{path});
        QVERIFY(ready.wait(5000));
    }

    void restartApp()
    {
        m_resume.reset(); // saves
        m_backend = std::make_unique<FakePlayerBackend>();
        m_resume = std::make_unique<ResumeService>(m_backend.get(), m_history.get(), m_identifier.get(),
                                                   m_settings.get(), m_osd.get(), 60000);
    }

    void addTracks()
    {
        TrackList tracks = state().tracks();
        tracks.append(Track{TrackType::Audio, 2, {}, QStringLiteral("spa"), QStringLiteral("aac"), false, false});
        tracks.append(Track{TrackType::Subtitle, 2, {}, QStringLiteral("eng"), QStringLiteral("ass"), false, false});
        state().setTracks(tracks);
    }

private Q_SLOTS:
    void init()
    {
        m_backend = std::make_unique<FakePlayerBackend>();
        m_history = std::make_unique<HistoryStore>(m_dir.filePath(QStringLiteral("h%1.sqlite").arg(++m_counter)));
        m_identifier = std::make_unique<MediaIdentifier>();
        m_settings = std::make_unique<SettingsStore>();
        m_osd = std::make_unique<Osd>();
        m_resume = std::make_unique<ResumeService>(m_backend.get(), m_history.get(), m_identifier.get(),
                                                   m_settings.get(), m_osd.get(), 60000);
    }

    void cleanup()
    {
        m_resume.reset();
        m_history.reset();
        m_identifier.reset();
        m_backend.reset();
    }

    void freshFileStartsAtZero()
    {
        open(makeFile(m_dir, QStringLiteral("new.mkv"), 'a'));
        QCOMPARE(state().position(), 0.0);
    }

    void resumesPositionTracksAndDelay()
    {
        const QString path = makeFile(m_dir, QStringLiteral("ep01.mkv"), 'b');
        open(path);
        addTracks();
        m_backend->seek(65.0, SeekMode::Absolute);
        m_backend->selectTrack(TrackType::Audio, 2);
        m_backend->selectTrack(TrackType::Subtitle, 2);
        m_backend->setSubtitleDelay(0.4);

        restartApp();
        QSignalSpy osd(m_osd.get(), &Osd::message);
        // The fake only has track 1 of each type until we add more, so add
        // them as soon as the file is loaded, like mpv's track-list.
        connect(m_backend.get(), &IPlayerBackend::fileLoaded, this, &TestResumeService::addTracks);
        open(path);

        QCOMPARE(state().position(), 65.0);
        QCOMPARE(selected(state(), TrackType::Audio), 2);
        QCOMPARE(selected(state(), TrackType::Subtitle), 2);
        QCOMPARE(state().subtitleDelay(), 0.4);
        QCOMPARE(osd.last().at(0).toString(), QStringLiteral("Resumed at 1:05"));
    }

    void resumesAfterRenameAndMove()
    {
        const QString path = makeFile(m_dir, QStringLiteral("Show - 01.mkv"), 'c');
        open(path);
        m_backend->seek(90.0, SeekMode::Absolute);
        restartApp();

        QVERIFY(m_dir.path().size() > 0);
        QDir(m_dir.path()).mkdir(QStringLiteral("moved"));
        const QString moved = m_dir.filePath(QStringLiteral("moved/episode one.mkv"));
        QVERIFY(QFile::rename(path, moved));
        open(moved);
        QCOMPARE(state().position(), 90.0);
    }

    void subtitlesOffIsRemembered()
    {
        const QString path = makeFile(m_dir, QStringLiteral("off.mkv"), 'd');
        open(path);
        m_backend->selectTrack(TrackType::Subtitle, 1);
        m_backend->selectTrack(TrackType::Subtitle, -1);
        m_backend->seek(30.0, SeekMode::Absolute);
        restartApp();
        open(path);
        QCOMPARE(selected(state(), TrackType::Subtitle), -1);
    }

    void externalSubtitleIsLoadedAgain()
    {
        const QString video = makeFile(m_dir, QStringLiteral("withsubs.mkv"), 'k');
        const QString srt = m_dir.filePath(QStringLiteral("withsubs.spa.srt"));
        QFile f(srt);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.close();
        open(video);
        m_backend->addSubtitle(MediaSource{srt}); // downloaded and used
        m_backend->seek(30.0, SeekMode::Absolute);
        restartApp();
        open(video);
        QTRY_VERIFY(std::ranges::any_of(state().tracks(), [&](const Track &t) {
            return t.type == TrackType::Subtitle && t.external && t.selected && t.externalFile == srt;
        }));
    }

    void missingExternalSubtitleIsSkipped()
    {
        const QString video = makeFile(m_dir, QStringLiteral("lostsubs.mkv"), 'l');
        const QString srt = m_dir.filePath(QStringLiteral("lost.srt"));
        { QFile f(srt); QVERIFY(f.open(QIODevice::WriteOnly)); }
        open(video);
        m_backend->addSubtitle(MediaSource{srt});
        m_backend->seek(30.0, SeekMode::Absolute);
        restartApp();
        QVERIFY(QFile::remove(srt));
        open(video);
        QTest::qWait(200);
        QVERIFY(std::ranges::none_of(state().tracks(), [](const Track &t) { return t.external; }));
        QCOMPARE(state().position(), 30.0); // the rest still resumes
    }

    void nearTheStartIsNotResumed()
    {
        const QString path = makeFile(m_dir, QStringLiteral("start.mkv"), 'e');
        open(path);
        m_backend->seek(4.0, SeekMode::Absolute);
        restartApp();
        QSignalSpy osd(m_osd.get(), &Osd::message);
        open(path);
        QCOMPARE(state().position(), 0.0);
        QCOMPARE(osd.count(), 0);
    }

    void watchedToTheEndStartsOver()
    {
        const QString path = makeFile(m_dir, QStringLiteral("end.mkv"), 'f');
        open(path);
        m_backend->advance(FakePlayerBackend::kDuration); // end of file
        restartApp();
        open(path);
        QCOMPARE(state().position(), 0.0);
    }

    void switchingFilesSavesThePreviousOne()
    {
        const QString a = makeFile(m_dir, QStringLiteral("a.mkv"), 'g');
        const QString b = makeFile(m_dir, QStringLiteral("b.mkv"), 'h');
        open(a);
        m_backend->seek(50.0, SeekMode::Absolute);
        open(b);
        m_backend->seek(70.0, SeekMode::Absolute);
        open(a);
        QCOMPARE(state().position(), 50.0);
        open(b);
        QCOMPARE(state().position(), 70.0);
    }

    void resumeCanBeTurnedOff()
    {
        const QString path = makeFile(m_dir, QStringLiteral("pref.mkv"), 'i');
        open(path);
        m_backend->seek(80.0, SeekMode::Absolute);
        restartApp();
        QVERIFY(m_settings->set(settings::kResume, false));
        open(path);
        QCOMPARE(state().position(), 0.0);
    }

    void pausingSaves()
    {
        const QString path = makeFile(m_dir, QStringLiteral("pause.mkv"), 'j');
        open(path);
        m_backend->seek(40.0, SeekMode::Absolute);
        m_backend->setPaused(true);
        // Not through restartApp (which saves on destruction): read the store.
        auto memory = m_history->memory(*MediaIdentifier::computeNow(path));
        memory.waitForFinished();
        QCOMPARE(memory.result().value()->position, 40.0);
    }
};

QTEST_GUILESS_MAIN(TestResumeService)
#include "tst_resume_service.moc"
