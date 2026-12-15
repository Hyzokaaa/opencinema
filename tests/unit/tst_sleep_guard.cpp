// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "fake_power_inhibitor.h"
#include "player_state.h"
#include "sleep_guard.h"

#include <QTest>

#include <memory>

using namespace ol;

class TestSleepGuard : public QObject
{
    Q_OBJECT

    static constexpr int kDelay = 50;

    PlayerState m_state;
    FakePowerInhibitor m_inhibitor;
    std::unique_ptr<SleepGuard> m_guard;

    void playVideo()
    {
        m_state.setHasMedia(true);
        m_state.setVideoWidth(1280);
        m_state.setPaused(false);
    }

private Q_SLOTS:
    void init()
    {
        m_state.resetMedia();
        m_state.setPaused(true);
        m_inhibitor.calls.clear();
        m_guard = std::make_unique<SleepGuard>(&m_state, &m_inhibitor, kDelay);
    }

    void cleanup() { m_guard.reset(); }

    void nothingPlayingAsksNothing()
    {
        QVERIFY(m_inhibitor.calls.isEmpty());
        QCOMPARE(m_guard->current(), Inhibition::None);
    }

    void videoKeepsTheScreenOn()
    {
        playVideo();
        QCOMPARE(m_inhibitor.current(), Inhibition::SleepAndScreen);
    }

    void audioOnlyKeepsTheSystemAwake()
    {
        m_state.setHasMedia(true);
        m_state.setPaused(false);
        QCOMPARE(m_inhibitor.current(), Inhibition::Sleep);
        // The video track shows up a moment later: the screen stays on too.
        m_state.setVideoWidth(1920);
        QCOMPARE(m_inhibitor.current(), Inhibition::SleepAndScreen);
    }

    void pauseReleasesAfterTheGracePeriod()
    {
        playVideo();
        m_state.setPaused(true);
        QCOMPARE(m_inhibitor.current(), Inhibition::SleepAndScreen); // not yet
        QTRY_COMPARE(m_inhibitor.current(), Inhibition::None);
        QCOMPARE(m_inhibitor.calls, (QList<Inhibition>{Inhibition::SleepAndScreen, Inhibition::None}));
    }

    void nextEpisodeDoesNotDropIt()
    {
        playVideo();
        // Between files there is briefly nothing loaded.
        m_state.resetMedia();
        playVideo();
        QTest::qWait(kDelay * 3);
        QCOMPARE(m_inhibitor.calls, (QList<Inhibition>{Inhibition::SleepAndScreen}));
    }

    void destroyingReleases()
    {
        playVideo();
        m_guard.reset();
        QCOMPARE(m_inhibitor.current(), Inhibition::None);
    }
};

QTEST_GUILESS_MAIN(TestSleepGuard)
#include "tst_sleep_guard.moc"
