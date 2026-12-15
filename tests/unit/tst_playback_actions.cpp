// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "action_registry.h"
#include "fake_player_backend.h"
#include "osd.h"
#include "playback_actions.h"
#include "player_state.h"

#include <QSignalSpy>
#include <QTest>
#include <QUrl>

#include <memory>

using namespace ol;

namespace {

const Track kVideo{TrackType::Video, 1, {}, {}, QStringLiteral("h264"), true, false};

Track audio(int id, const char *lang, bool selected)
{
    return Track{TrackType::Audio, id, {}, QString::fromLatin1(lang), QStringLiteral("aac"), selected, false};
}

Track sub(int id, const char *lang, bool selected)
{
    return Track{TrackType::Subtitle, id, {}, QString::fromLatin1(lang), QStringLiteral("subrip"), selected, false};
}

} // namespace

class TestPlaybackActions : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<FakePlayerBackend> m_backend;
    std::unique_ptr<Osd> m_osd;
    std::unique_ptr<PlaybackActions> m_playback;
    std::unique_ptr<ActionRegistry> m_registry;

    PlayerState &state() { return *m_backend->state(); }
    bool trigger(const char *id, const QVariant &arg = {})
    {
        return m_registry->trigger(QString::fromLatin1(id), arg).has_value();
    }

private Q_SLOTS:
    void init()
    {
        m_backend = std::make_unique<FakePlayerBackend>();
        m_osd = std::make_unique<Osd>();
        m_playback = std::make_unique<PlaybackActions>(m_backend.get(), m_osd.get());
        m_registry = std::make_unique<ActionRegistry>();
        QVERIFY(m_playback->registerInto(*m_registry));
        m_backend->load(MediaSource{QStringLiteral("/videos/movie.mkv")});
    }

    void cleanup()
    {
        m_playback.reset();
        m_registry.reset();
        m_osd.reset();
        m_backend.reset();
    }

    void registeringTwiceFails()
    {
        QVERIFY(!m_playback->registerInto(*m_registry));
    }

    void mediaActionsNeedMedia()
    {
        m_backend->stop();
        QVERIFY(!trigger("playback.togglePause"));
        QVERIFY(!trigger("playback.seek", 5.0));
        // Volume works without media.
        QVERIFY(trigger("audio.volumeStep", -5.0));
    }

    void activatePausesOrAsksForAFile()
    {
        int dialogs = 0;
        QVERIFY(m_registry->add({QStringLiteral("file.openDialog"), QStringLiteral("Open"),
                                 [&](const QVariant &) { ++dialogs; }, {}}));
        QVERIFY(trigger("playback.activate"));
        QVERIFY(state().paused());
        QCOMPARE(dialogs, 0);
        m_backend->stop();
        QVERIFY(trigger("playback.activate"));
        QCOMPARE(dialogs, 1);
    }

    void pauseOnlyPauses()
    {
        QVERIFY(trigger("playback.pause"));
        QVERIFY(state().paused());
        QVERIFY(trigger("playback.pause"));
        QVERIFY(state().paused());
    }

    void togglePauseAnnounces()
    {
        QSignalSpy osd(m_osd.get(), &Osd::message);
        QVERIFY(trigger("playback.togglePause"));
        QVERIFY(state().paused());
        QCOMPARE(osd.takeFirst().at(0).toString(), QStringLiteral("Paused"));
    }

    void seekIsRelative()
    {
        QVERIFY(trigger("playback.seek", 30.0));
        QVERIFY(trigger("playback.seek", -10.0));
        QCOMPARE(state().position(), 20.0);
    }

    void volumeIsClampedAndAnnounced()
    {
        QSignalSpy osd(m_osd.get(), &Osd::message);
        for (int i = 0; i < 20; ++i)
            QVERIFY(trigger("audio.volumeStep", 5.0));
        QCOMPARE(state().volume(), IPlayerBackend::kMaxVolume);
        QCOMPARE(osd.last().at(0).toString(), QStringLiteral("Volume 130%"));

        for (int i = 0; i < 40; ++i)
            QVERIFY(trigger("audio.volumeStep", -5.0));
        QCOMPARE(state().volume(), 0.0);
    }

    void volumeUpUnmutes()
    {
        QVERIFY(trigger("audio.toggleMute"));
        QVERIFY(state().muted());
        QVERIFY(trigger("audio.volumeStep", 5.0));
        QVERIFY(!state().muted());
    }

    void speedStepsWithoutDriftAndClamps()
    {
        for (int i = 0; i < 3; ++i)
            QVERIFY(trigger("playback.speedStep", 0.1));
        QCOMPARE(state().speed(), 1.3);

        for (int i = 0; i < 50; ++i)
            QVERIFY(trigger("playback.speedStep", -0.1));
        QCOMPARE(state().speed(), PlaybackActions::kMinSpeed);

        QVERIFY(trigger("playback.speedReset"));
        QCOMPARE(state().speed(), 1.0);
    }

    void audioCyclesAndWraps()
    {
        state().setTracks({kVideo, audio(1, "eng", true), audio(2, "spa", false)});
        QSignalSpy osd(m_osd.get(), &Osd::message);

        QVERIFY(trigger("tracks.cycleAudio"));
        QVERIFY(state().tracks()[2].selected);
        QCOMPARE(osd.last().at(0).toString(), QStringLiteral("Audio: Spanish (aac)"));

        QVERIFY(trigger("tracks.cycleAudio"));
        QVERIFY(state().tracks()[1].selected);
    }

    void subtitlesCycleThroughOff()
    {
        state().setTracks({kVideo, sub(1, "eng", false), sub(2, "spa", false)});
        QSignalSpy osd(m_osd.get(), &Osd::message);
        const auto selectedSub = [this] {
            for (const Track &t : state().tracks())
                if (t.type == TrackType::Subtitle && t.selected)
                    return t.id;
            return -1;
        };

        QVERIFY(trigger("tracks.cycleSubtitle"));
        QCOMPARE(selectedSub(), 1);
        QVERIFY(trigger("tracks.cycleSubtitle"));
        QCOMPARE(selectedSub(), 2);
        QVERIFY(trigger("tracks.cycleSubtitle"));
        QCOMPARE(selectedSub(), -1);
        QCOMPARE(osd.last().at(0).toString(), QStringLiteral("Subtitles: off"));
        QVERIFY(trigger("tracks.cycleSubtitle"));
        QCOMPARE(selectedSub(), 1);
    }

    void noSubtitlesIsAnnounced()
    {
        state().setTracks({kVideo});
        QSignalSpy osd(m_osd.get(), &Osd::message);
        QVERIFY(trigger("tracks.cycleSubtitle"));
        QCOMPARE(osd.last().at(0).toString(), QStringLiteral("No subtitles"));
    }

    void openAcceptsUrlsAndPaths()
    {
        m_backend->stop();
        QVERIFY(trigger("file.open", QUrl::fromLocalFile(QStringLiteral("/videos/a.mkv"))));
        QCOMPARE(state().mediaTitle(), QStringLiteral("a.mkv"));
        QVERIFY(trigger("file.open", QStringLiteral("/videos/b.mkv")));
        QCOMPARE(state().mediaTitle(), QStringLiteral("b.mkv"));
        QVERIFY(trigger("file.open", QStringLiteral("av://lavfi:testsrc")));
        QCOMPARE(state().mediaTitle(), QStringLiteral("lavfi:testsrc"));
    }

    void openingSubtitleFileAddsIt()
    {
        QVERIFY(trigger("file.open", QStringLiteral("/subs/Movie.ES.SRT")));
        QCOMPARE(state().mediaTitle(), QStringLiteral("movie.mkv")); // still the same video
        QCOMPARE(tracksOfType(state().tracks(), TrackType::Subtitle).size(), 2);

        m_backend->stop();
        QSignalSpy osd(m_osd.get(), &Osd::message);
        QVERIFY(trigger("file.open", QStringLiteral("/subs/movie.srt")));
        QCOMPARE(m_backend->loadCount(), 1);
        QCOMPARE(osd.last().at(0).toString(), QStringLiteral("Open a video before its subtitles"));
    }

    void openCanStartPaused()
    {
        QVERIFY(trigger("file.open", QVariantMap{{QStringLiteral("location"), QStringLiteral("/videos/a.mkv")},
                                                 {QStringLiteral("paused"), true}}));
        QCOMPARE(state().mediaTitle(), QStringLiteral("a.mkv"));
        QVERIFY(state().paused());
        // A plain open plays, whatever the previous file was doing.
        QVERIFY(trigger("file.open", QStringLiteral("/videos/b.mkv")));
        QVERIFY(!state().paused());
    }

    void openFailureIsAnnounced()
    {
        QSignalSpy osd(m_osd.get(), &Osd::message);
        QVERIFY(trigger("file.open", QStringLiteral("/videos/missing.mkv")));
        QTRY_VERIFY(!osd.isEmpty());
        QVERIFY(osd.last().at(0).toString().startsWith(QLatin1String("Cannot open missing.mkv")));
    }

    void openResetsSubtitleDelay()
    {
        QVERIFY(trigger("subtitles.delayStep", 0.5));
        QVERIFY(trigger("file.open", QStringLiteral("/videos/next.mkv")));
        QCOMPARE(state().subtitleDelay(), 0.0);
    }

    void seekToIsAbsolute()
    {
        QVERIFY(trigger("playback.seek", 30.0));
        QVERIFY(trigger("playback.seekTo", 12.5));
        QCOMPARE(state().position(), 12.5);
        QVERIFY(trigger("playback.seekTo", -3.0));
        QCOMPARE(state().position(), 0.0);
    }

    void setVolumeAndSpeedClamp()
    {
        QVERIFY(trigger("audio.setVolume", 500.0));
        QCOMPARE(state().volume(), IPlayerBackend::kMaxVolume);
        QVERIFY(trigger("playback.setSpeed", 0.01));
        QCOMPARE(state().speed(), PlaybackActions::kMinSpeed);
        // A later step builds on the value just set.
        QVERIFY(trigger("audio.volumeStep", -10.0));
        QCOMPARE(state().volume(), IPlayerBackend::kMaxVolume - 10.0);
    }

    void selectTrackById()
    {
        state().setTracks({kVideo, audio(1, "eng", true), audio(2, "jpn", false), sub(3, "spa", true)});
        QSignalSpy osd(m_osd.get(), &Osd::message);

        QVERIFY(trigger("tracks.selectAudio", 2));
        QVERIFY(state().tracks()[2].selected);
        QCOMPARE(osd.last().at(0).toString(), QStringLiteral("Audio: Japanese (aac)"));

        QVERIFY(trigger("tracks.selectSubtitle", -1));
        QVERIFY(!state().tracks()[3].selected);
        QCOMPARE(osd.last().at(0).toString(), QStringLiteral("Subtitles: off"));

        // Unknown ids change nothing.
        const int before = osd.count();
        QVERIFY(trigger("tracks.selectAudio", 99));
        QCOMPARE(osd.count(), before);
        QVERIFY(state().tracks()[2].selected);
    }

    void subtitleDelayStepsWithoutDrift()
    {
        QSignalSpy osd(m_osd.get(), &Osd::message);
        for (int i = 0; i < 3; ++i)
            QVERIFY(trigger("subtitles.delayStep", 0.1));
        QCOMPARE(state().subtitleDelay(), 0.3);
        QCOMPARE(osd.last().at(0).toString(), QStringLiteral("Subtitle delay +0.30 s"));
        for (int i = 0; i < 5; ++i)
            QVERIFY(trigger("subtitles.delayStep", -0.1));
        QCOMPARE(state().subtitleDelay(), -0.2);
        QVERIFY(trigger("subtitles.delayReset"));
        QCOMPARE(state().subtitleDelay(), 0.0);
    }

    void loadSubtitleAddsAndSelects()
    {
        QVERIFY(trigger("subtitles.load", QUrl::fromLocalFile(QStringLiteral("/subs/movie.es.srt"))));
        const TrackList subs = tracksOfType(state().tracks(), TrackType::Subtitle);
        QCOMPARE(subs.size(), 2);
        QVERIFY(subs.last().external);
        QVERIFY(subs.last().selected);
        QCOMPARE(subs.last().title, QStringLiteral("movie.es.srt"));
    }
};

QTEST_GUILESS_MAIN(TestPlaybackActions)
#include "tst_playback_actions.moc"
