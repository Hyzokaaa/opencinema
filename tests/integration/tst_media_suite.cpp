// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

// Every file of the reference media suite (tests/media/generate.sh) loads
// and plays to the end with the real engine. Skipped unless OL_MEDIA_DIR
// points at the generated files.

#include "mpv_backend.h"
#include "player_state.h"

#include <QDir>
#include <QSignalSpy>
#include <QTest>

using namespace ol;

class TestMediaSuite : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void plays_data()
    {
        QTest::addColumn<QString>("path");
        const QString dir = qEnvironmentVariable("OL_MEDIA_DIR");
        if (dir.isEmpty())
            return;
        const QFileInfoList files = QDir(dir).entryInfoList(QDir::Files, QDir::Name);
        for (const QFileInfo &fi : files)
            QTest::newRow(qPrintable(fi.fileName())) << fi.absoluteFilePath();
    }

    void plays()
    {
        if (qEnvironmentVariableIsEmpty("OL_MEDIA_DIR"))
            QSKIP("OL_MEDIA_DIR not set (generate with tests/media/generate.sh)");
        QFETCH(QString, path);

        MpvBackend::Options options;
        options.headless = true;
        auto backend = MpvBackend::create(options);
        QVERIFY2(backend, qPrintable(backend ? QString() : backend.error().message));
        MpvBackend *player = backend->get();
        QSignalSpy failed(player, &IPlayerBackend::playbackFailed);
        QSignalSpy ended(player, &IPlayerBackend::endOfFile);

        auto load = player->load(MediaSource{path});
        QTRY_VERIFY_WITH_TIMEOUT(load.isFinished(), 10000);
        QVERIFY2(load.result().has_value(), qPrintable(load.result() ? QString() : load.result().error().message));
        QTRY_VERIFY_WITH_TIMEOUT(ended.count() > 0 || failed.count() > 0, 15000);
        QCOMPARE(failed.count(), 0);
        QVERIFY(player->state()->duration() > 0.5);
    }
};

QTEST_GUILESS_MAIN(TestMediaSuite)
#include "tst_media_suite.moc"
