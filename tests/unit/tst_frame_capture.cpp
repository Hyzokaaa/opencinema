// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "action_registry.h"
#include "fake_player_backend.h"
#include "frame_capture.h"
#include "osd.h"
#include "player_state.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>

#include <memory>

using namespace ol;

class TestFrameCapture : public QObject
{
    Q_OBJECT

    QTemporaryDir m_scratch;
    QTemporaryDir m_pictures;
    std::unique_ptr<FakePlayerBackend> m_backend;
    std::unique_ptr<Osd> m_osd;
    std::unique_ptr<FrameCapture> m_capture;
    std::unique_ptr<ActionRegistry> m_registry;

private Q_SLOTS:
    void init()
    {
        m_backend = std::make_unique<FakePlayerBackend>();
        m_osd = std::make_unique<Osd>();
        m_capture = std::make_unique<FrameCapture>(m_backend.get(), m_osd.get(), m_scratch.path());
        m_registry = std::make_unique<ActionRegistry>();
        QVERIFY(m_capture->registerInto(*m_registry));
    }

    void namesTheFrameAfterTheVideoAndTheTime()
    {
        QCOMPARE(FrameCapture::fileName(QStringLiteral("/videos/Salt and Ember.mkv"), {}, 3723.9),
                 QStringLiteral("Salt and Ember 01-02-03.png"));
        QCOMPARE(FrameCapture::fileName(QStringLiteral("file:///videos/Amber%20Tide.mp4"), {}, 5),
                 QStringLiteral("Amber Tide 00-00-05.png"));
        // A stream: its title, without what a file name cannot hold.
        QCOMPARE(FrameCapture::fileName(QStringLiteral("https://example.invalid/live"), QStringLiteral("News: 24/7"), 0),
                 QStringLiteral("News 24 7 00-00-00.png"));
        QCOMPARE(FrameCapture::fileName({}, {}, -1), QStringLiteral("Frame 00-00-00.png"));
    }

    void onlyWithAVideoOnScreen()
    {
        QVERIFY(!m_registry->trigger(QStringLiteral("video.saveFrame"), m_pictures.filePath(QStringLiteral("a.png"))));
        QVERIFY(m_backend->load(MediaSource{QStringLiteral("/music/song.flac")}).result());
        QVERIFY(!m_registry->trigger(QStringLiteral("video.saveFrame"), m_pictures.filePath(QStringLiteral("a.png"))));
        m_backend->state()->setVideoWidth(1920);
        QVERIFY(m_registry->info(QStringLiteral("video.saveFrame"))->enabled);
    }

    void savesIntoTheChosenFile()
    {
        QVERIFY(m_backend->load(MediaSource{QStringLiteral("/videos/Film.mkv")}).result());
        m_backend->state()->setVideoWidth(1920);
        QSignalSpy finished(m_capture.get(), &FrameCapture::finished);
        QSignalSpy osd(m_osd.get(), &Osd::message);
        const QString target = m_pictures.filePath(QStringLiteral("Film 00-00-00.png"));

        QVERIFY(m_registry->trigger(QStringLiteral("video.saveFrame"), QUrl::fromLocalFile(target)));
        QTRY_COMPARE(finished.size(), 1);
        QCOMPARE(finished.first().at(1).toBool(), true);
        QFile saved(target);
        QVERIFY(saved.open(QIODevice::ReadOnly));
        QCOMPARE(saved.readAll(), QByteArray("frame"));
        QCOMPARE(osd.last().first().toString(), QStringLiteral("Frame saved: Film 00-00-00.png"));
        // The engine's own copy is gone.
        QVERIFY(QDir(m_scratch.path()).isEmpty());
    }

    void saysWhenItCannot()
    {
        QVERIFY(m_backend->load(MediaSource{QStringLiteral("/videos/Film.mkv")}).result());
        m_backend->state()->setVideoWidth(1920);
        QSignalSpy finished(m_capture.get(), &FrameCapture::finished);
        QSignalSpy osd(m_osd.get(), &Osd::message);

        m_backend->failFrames = true;
        QVERIFY(m_registry->trigger(QStringLiteral("video.saveFrame"), m_pictures.filePath(QStringLiteral("x.png"))));
        QTRY_COMPARE(finished.size(), 1);
        QCOMPARE(finished.first().at(1).toBool(), false);
        QCOMPARE(osd.last().first().toString(), QStringLiteral("Could not save the frame: no frame"));

        // A folder that does not exist: the copy fails.
        m_backend->failFrames = false;
        QVERIFY(m_registry->trigger(QStringLiteral("video.saveFrame"),
                                    m_pictures.filePath(QStringLiteral("missing/y.png"))));
        QTRY_COMPARE(finished.size(), 2);
        QCOMPARE(finished.last().at(1).toBool(), false);
        QCOMPARE(osd.last().first().toString(), QStringLiteral("Could not save the frame"));
        QVERIFY(QDir(m_scratch.path()).isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestFrameCapture)
#include "tst_frame_capture.moc"
