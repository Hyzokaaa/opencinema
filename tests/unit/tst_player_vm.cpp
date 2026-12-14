// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "fake_player_backend.h"
#include "player_state.h"
#include "player_vm.h"

#include <QSignalSpy>
#include <QTest>

using namespace oc;

class TestPlayerVm : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void openLoadsMediaAndMirrorsState()
    {
        FakePlayerBackend backend;
        PlayerVm vm(&backend);
        QSignalSpy hasMedia(&vm, &PlayerVm::hasMediaChanged);
        QSignalSpy loaded(&vm, &PlayerVm::fileLoaded);

        vm.open(QUrl::fromLocalFile(QStringLiteral("/videos/movie.mkv")));

        QVERIFY(vm.hasMedia());
        QCOMPARE(hasMedia.count(), 1);
        QCOMPARE(loaded.count(), 1);
        QCOMPARE(vm.title(), QStringLiteral("movie.mkv"));
        QCOMPARE(vm.duration(), FakePlayerBackend::kDuration);
        QVERIFY(vm.error().isEmpty());
    }

    void failedOpenSetsError()
    {
        FakePlayerBackend backend;
        PlayerVm vm(&backend);

        vm.open(QUrl::fromLocalFile(QStringLiteral("/videos/missing.mkv")));

        // The result continuation runs on the event loop.
        QTRY_VERIFY(vm.error().contains(QLatin1String("missing.mkv")));
        QVERIFY(!vm.hasMedia());
    }

    void openClearsPreviousError()
    {
        FakePlayerBackend backend;
        PlayerVm vm(&backend);
        vm.open(QUrl::fromLocalFile(QStringLiteral("/videos/missing.mkv")));
        QTRY_VERIFY(!vm.error().isEmpty());

        vm.open(QUrl::fromLocalFile(QStringLiteral("/videos/ok.mkv")));

        QVERIFY(vm.error().isEmpty());
    }

    void togglePauseFlipsBackendState()
    {
        FakePlayerBackend backend;
        PlayerVm vm(&backend);
        vm.open(QUrl::fromLocalFile(QStringLiteral("/videos/movie.mkv")));
        QSignalSpy paused(&vm, &PlayerVm::pausedChanged);

        vm.togglePause();
        QVERIFY(vm.paused());
        vm.togglePause();
        QVERIFY(!vm.paused());
        QCOMPARE(paused.count(), 2);
    }

    void seeksAreForwarded()
    {
        FakePlayerBackend backend;
        PlayerVm vm(&backend);
        vm.open(QUrl::fromLocalFile(QStringLiteral("/videos/movie.mkv")));

        vm.seekAbsolute(30.0);
        QCOMPARE(vm.position(), 30.0);
        vm.seekRelative(-5.0);
        QCOMPARE(vm.position(), 25.0);
    }

    void positionFollowsPlayback()
    {
        FakePlayerBackend backend;
        PlayerVm vm(&backend);
        QSignalSpy eof(&vm, &PlayerVm::endOfFile);
        vm.open(QUrl::fromLocalFile(QStringLiteral("/videos/movie.mkv")));

        backend.advance(10.0);
        QCOMPARE(vm.position(), 10.0);
        backend.advance(FakePlayerBackend::kDuration);
        QCOMPARE(vm.position(), FakePlayerBackend::kDuration);
        QCOMPARE(eof.count(), 1);
    }

    void stopClearsMedia()
    {
        FakePlayerBackend backend;
        PlayerVm vm(&backend);
        vm.open(QUrl::fromLocalFile(QStringLiteral("/videos/movie.mkv")));

        vm.stop();

        QVERIFY(!vm.hasMedia());
        QCOMPARE(vm.duration(), 0.0);
    }

    void statsReflectVideoInfo()
    {
        FakePlayerBackend backend;
        PlayerVm vm(&backend);
        QSignalSpy stats(&vm, &PlayerVm::statsChanged);

        backend.state()->setHwdecCurrent(QStringLiteral("vaapi"));
        backend.state()->setVideoWidth(1280);

        QCOMPARE(stats.count(), 2);
        QCOMPARE(vm.stats().value(QStringLiteral("hwdec")).toString(), QStringLiteral("vaapi"));
        QCOMPARE(vm.stats().value(QStringLiteral("width")).toInt(), 1280);
    }

    void engineIsTheBackend()
    {
        FakePlayerBackend backend;
        PlayerVm vm(&backend);
        QCOMPARE(vm.engine(), &backend);
    }
};

QTEST_GUILESS_MAIN(TestPlayerVm)
#include "tst_player_vm.moc"
