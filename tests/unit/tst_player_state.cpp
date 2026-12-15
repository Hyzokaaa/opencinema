// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "player_state.h"

#include <QSignalSpy>
#include <QTest>

using namespace ol;

class TestPlayerState : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void emitsOnlyOnChange()
    {
        PlayerState state;
        QSignalSpy spy(&state, &PlayerState::positionChanged);
        state.setPosition(1.5);
        state.setPosition(1.5);
        state.setPosition(2.0);
        QCOMPARE(spy.count(), 2);
        QCOMPARE(state.position(), 2.0);
    }

    void videoInfoSharesOneSignal()
    {
        PlayerState state;
        QSignalSpy spy(&state, &PlayerState::videoInfoChanged);
        state.setVideoWidth(1920);
        state.setVideoHeight(1080);
        state.setHwdecCurrent(QStringLiteral("vaapi"));
        QCOMPARE(spy.count(), 3);
    }

    void tracksCompareByValue()
    {
        PlayerState state;
        QSignalSpy spy(&state, &PlayerState::tracksChanged);
        const TrackList tracks{Track{TrackType::Audio, 1, {}, QStringLiteral("eng"), QStringLiteral("aac"), true, false}};
        state.setTracks(tracks);
        state.setTracks(tracks);
        QCOMPARE(spy.count(), 1);
    }

    void resetMediaKeepsEngineInfo()
    {
        PlayerState state;
        state.setEngineVersion(QStringLiteral("mpv test"));
        state.setHasMedia(true);
        state.setDuration(60.0);
        state.setPosition(30.0);
        state.setHwdecCurrent(QStringLiteral("vaapi"));

        state.resetMedia();

        QVERIFY(!state.hasMedia());
        QCOMPARE(state.duration(), 0.0);
        QCOMPARE(state.position(), 0.0);
        QVERIFY(state.hwdecCurrent().isEmpty());
        QCOMPARE(state.engineVersion(), QStringLiteral("mpv test"));
    }
};

QTEST_GUILESS_MAIN(TestPlayerState)
#include "tst_player_state.moc"
