// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "fake_player_backend.h"
#include "fake_thumbnailer.h"
#include "player_state.h"
#include "settings_schema.h"
#include "settings_store.h"
#include "thumbnail_service.h"

#include <QSignalSpy>
#include <QTest>

using namespace ol;

class TestThumbnailService : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void onlyLocalVideos()
    {
        FakePlayerBackend backend;
        FakeThumbnailer thumbnailer;
        SettingsStore settings;
        ThumbnailService service(&thumbnailer, backend.state(), &settings);
        QVERIFY(!service.available());

        // A local file, once it shows a picture.
        QVERIFY(backend.load(MediaSource{QStringLiteral("/videos/Film.mkv")}).result());
        QVERIFY(!service.available()); // no size known yet: maybe music
        backend.state()->setVideoWidth(1920);
        QVERIFY(service.available());
        QCOMPARE(thumbnailer.sources.last(), QStringLiteral("/videos/Film.mkv"));

        QSignalSpy ready(&service, &ThumbnailService::ready);
        service.request(-3);
        QCOMPARE(thumbnailer.requests.last(), 0.0);
        thumbnailer.deliver(0);
        QCOMPARE(ready.size(), 1);

        // A stream: none.
        QVERIFY(backend.load(MediaSource{QStringLiteral("https://example.invalid/live")}).result());
        QVERIFY(!service.available());
        QVERIFY(thumbnailer.sources.last().isEmpty());
        service.request(10);
        QCOMPARE(thumbnailer.requests.size(), 1);
    }

    void followsTheOption()
    {
        FakePlayerBackend backend;
        FakeThumbnailer thumbnailer;
        SettingsStore settings;
        ThumbnailService service(&thumbnailer, backend.state(), &settings);
        QVERIFY(backend.load(MediaSource{QStringLiteral("/videos/Film.mkv")}).result());
        backend.state()->setVideoWidth(1920);
        QVERIFY(service.available());
        QVERIFY(settings.set(settings::kThumbnails, false));
        QVERIFY(!service.available());
        QVERIFY(thumbnailer.sources.last().isEmpty());
        QVERIFY(settings.set(settings::kThumbnails, true));
        QVERIFY(service.available());
    }

    void noThumbnailerNoPictures()
    {
        FakePlayerBackend backend;
        SettingsStore settings;
        ThumbnailService service(nullptr, backend.state(), &settings);
        QVERIFY(backend.load(MediaSource{QStringLiteral("/videos/Film.mkv")}).result());
        backend.state()->setVideoWidth(1920);
        QVERIFY(!service.available());
        service.request(5); // nothing to crash on
    }
};

QTEST_GUILESS_MAIN(TestThumbnailService)
#include "tst_thumbnail_service.moc"
