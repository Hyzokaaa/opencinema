// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "action_registry.h"
#include "fake_player_backend.h"
#include "osd.h"
#include "picture_controls.h"
#include "playback_actions.h"
#include "player_state.h"

#include <QSignalSpy>
#include <QTest>

using namespace ol;

class TestPictureControls : public QObject
{
    Q_OBJECT

    static QString last(const QSignalSpy &osd) { return osd.last().first().toString(); }

private Q_SLOTS:
    void changesThePictureAndSaysHow()
    {
        FakePlayerBackend backend;
        Osd osd;
        ActionRegistry registry;
        PictureControls picture(&backend, &osd);
        QVERIFY(picture.registerInto(registry));
        QSignalSpy shown(&osd, &Osd::message);
        QVERIFY(!registry.trigger(QStringLiteral("video.zoomStep"), 1)); // nothing playing
        QVERIFY(backend.load(MediaSource{QStringLiteral("/videos/Film.mkv")}).result());

        QVERIFY(!registry.info(QStringLiteral("video.resetPicture"))->enabled);
        QVERIFY(registry.trigger(QStringLiteral("video.aspect"), QStringLiteral("4:3")));
        QCOMPARE(backend.lastPicture.aspect, QStringLiteral("4:3"));
        QCOMPARE(last(shown), QStringLiteral("Aspect ratio: 4:3"));
        QVERIFY(registry.trigger(QStringLiteral("video.aspect"), QStringLiteral("3:1"))); // not offered: ignored
        QCOMPARE(backend.lastPicture.aspect, QStringLiteral("4:3"));
        QVERIFY(registry.trigger(QStringLiteral("video.aspectCycle")));
        QCOMPARE(backend.lastPicture.aspect, QStringLiteral("2.35:1"));

        QVERIFY(registry.trigger(QStringLiteral("video.zoomStep"), 1));
        QVERIFY(registry.trigger(QStringLiteral("video.zoomStep"), 1));
        QCOMPARE(last(shown), QStringLiteral("Zoom: 120 %"));
        QVERIFY(registry.trigger(QStringLiteral("video.fill")));
        QVERIFY(backend.lastPicture.fill);
        for (int i = 0; i < 5; ++i)
            QVERIFY(registry.trigger(QStringLiteral("video.rotate")));
        QCOMPARE(backend.lastPicture.rotation, 90);
        for (int i = 0; i < 30; ++i)
            QVERIFY(registry.trigger(QStringLiteral("video.brightnessStep"), 5));
        QCOMPARE(backend.lastPicture.brightness, 100); // no further
        QCOMPARE(last(shown), QStringLiteral("Brightness +100"));
        QVERIFY(registry.trigger(QStringLiteral("video.contrastStep"), -5));
        QCOMPARE(last(shown), QStringLiteral("Contrast -5"));
        QVERIFY(registry.trigger(QStringLiteral("video.saturationStep"), 5));

        // Another file: the picture stays as chosen.
        QVERIFY(backend.load(MediaSource{QStringLiteral("/videos/Next.mkv")}).result());
        QCOMPARE(picture.picture().zoom, 2.0);

        QVERIFY(registry.info(QStringLiteral("video.resetPicture"))->enabled);
        QVERIFY(registry.trigger(QStringLiteral("video.resetPicture")));
        QVERIFY(backend.lastPicture.isDefault());
        QCOMPARE(last(shown), QStringLiteral("Picture as it comes"));
    }

    void audioDelayStepsAndResetsWithTheFile()
    {
        FakePlayerBackend backend;
        Osd osd;
        ActionRegistry registry;
        PlaybackActions playback(&backend, &osd);
        QVERIFY(playback.registerInto(registry));
        QSignalSpy shown(&osd, &Osd::message);
        QVERIFY(registry.trigger(QStringLiteral("file.open"), QStringLiteral("/videos/Film.mkv")));
        QTRY_VERIFY(backend.state()->hasMedia());
        for (int i = 0; i < 3; ++i)
            QVERIFY(registry.trigger(QStringLiteral("audio.delayStep"), 0.1));
        QCOMPARE(backend.state()->audioDelay(), 0.3); // no drift
        QCOMPARE(last(shown), QStringLiteral("Audio delay +0.30 s"));
        QVERIFY(registry.trigger(QStringLiteral("file.open"), QStringLiteral("/videos/Next.mkv")));
        QCOMPARE(backend.state()->audioDelay(), 0.0);
        QVERIFY(registry.trigger(QStringLiteral("audio.delayStep"), -0.1));
        QVERIFY(registry.trigger(QStringLiteral("audio.delayReset")));
        QCOMPARE(backend.state()->audioDelay(), 0.0);
    }
};

QTEST_GUILESS_MAIN(TestPictureControls)
#include "tst_picture_controls.moc"
