// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

// EngineClient against fake_engine, a real child process speaking the
// SubHunter engine protocol.

#include "engine_client.h"

#include <QFile>
#include <QProcess>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace ol;

namespace {

template<typename T>
T await(QFuture<T> future, int ms = 10000)
{
    QElapsedTimer t;
    t.start();
    while (!future.isFinished() && t.elapsed() < ms)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    if (!future.isFinished())
        qFatal("future did not finish");
    return future.result();
}

EngineCommand fakeEngine()
{
    return {QStringLiteral(FAKE_ENGINE_PATH), {}};
}

} // namespace

class TestEngineClient : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void cleanup() { qunsetenv("FAKE_ENGINE_MODE"); }

    void noCommandMeansUnavailable()
    {
        EngineClient client(std::nullopt);
        QVERIFY(!client.isAvailable());
        QCOMPARE(await(client.startSearch({})).error().code, Error::Code::Unsupported);
    }

    void searchStreamsStatusesAndResults()
    {
        EngineClient client(fakeEngine());
        QVERIFY(client.isAvailable());
        QVERIFY(!client.isRunning()); // started lazily
        QSignalSpy statuses(&client, &ISubtitleEngine::providerStatusChanged);
        QSignalSpy results(&client, &ISubtitleEngine::resultsFound);
        QSignalSpy done(&client, &ISubtitleEngine::searchFinished);

        const auto id = await(client.startSearch({QStringLiteral("/v.mkv"), {QStringLiteral("spa")}, 8000}));
        QVERIFY(id);
        QCOMPARE(*id, QStringLiteral("s1"));
        QVERIFY(client.isRunning());
        QVERIFY(client.canSync());
        QTRY_COMPARE(done.count(), 1);

        QCOMPARE(results.count(), 1);
        const auto list = results[0][1].value<QList<SubtitleResult>>();
        QCOMPARE(list.size(), 2);
        QCOMPARE(list[0].score, 100);
        QCOMPARE(list[0].matchedBy, QStringLiteral("hash"));
        QCOMPARE(statuses.count(), 4);
        const auto beta = statuses.last()[1].value<ProviderStatus>();
        QCOMPARE(beta.provider, QStringLiteral("beta"));
        QCOMPARE(beta.state, ProviderState::Failed);
        QCOMPARE(beta.error, QStringLiteral("fake outage"));
    }

    void downloadReturnsTheFile()
    {
        QTemporaryDir dir;
        EngineClient client(fakeEngine());
        await(client.startSearch({QStringLiteral("/v.mkv"), {}, 8000}));
        const auto d = await(client.download(QStringLiteral("s1:1"), dir.path(), QStringLiteral("/v.mkv")));
        QVERIFY(d);
        QVERIFY(QFile::exists(d->path));
        QCOMPARE(d->language, QStringLiteral("spa"));
        QCOMPARE(await(client.download(QStringLiteral("s1:9"), dir.path(), {})).error().code, Error::Code::NotFound);
    }

    void syncReportsItsOutcome()
    {
        EngineClient client(fakeEngine());
        QSignalSpy synced(&client, &ISubtitleEngine::syncFinished);
        const auto id = await(client.startSync(QStringLiteral("/v.mkv"), QStringLiteral("/a.srt"), QStringLiteral("/b.srt")));
        QVERIFY(id);
        QTRY_COMPARE(synced.count(), 1);
        QCOMPARE(synced[0][1].value<SyncOutcome>(), SyncOutcome::Synced);
        QCOMPARE(synced[0][2].toString(), QStringLiteral("/b.srt"));
    }

    void capabilitiesComeFromTheEngine()
    {
        qputenv("FAKE_ENGINE_MODE", "no-sync");
        EngineClient client(fakeEngine());
        await(client.startSearch({QStringLiteral("/v.mkv"), {}, 8000}));
        QVERIFY(!client.canSync());
    }

    void crashFailsTheCallAndTheNextCallRestarts()
    {
        qputenv("FAKE_ENGINE_MODE", "crash-on-search");
        EngineClient client(fakeEngine());
        const auto r = await(client.startSearch({QStringLiteral("/v.mkv"), {}, 8000}));
        QCOMPARE(r.error().code, Error::Code::Engine);
        QTRY_VERIFY(!client.isRunning());

        qunsetenv("FAKE_ENGINE_MODE");
        QVERIFY(await(client.startSearch({QStringLiteral("/v.mkv"), {}, 8000})));
        QVERIFY(client.isRunning());
    }

    void missingProgramFailsCleanly()
    {
        EngineClient client(EngineCommand{QStringLiteral("/nonexistent/subhunter-engine"), {}});
        QVERIFY(client.isAvailable()); // configured, but cannot start
        const auto r = await(client.startSearch({QStringLiteral("/v.mkv"), {}, 8000}));
        QCOMPARE(r.error().code, Error::Code::Engine);
        QVERIFY(r.error().message.contains(QLatin1String("cannot start")));
    }

    void unresponsiveEngineIsKilledByTheHeartbeat()
    {
        qputenv("FAKE_ENGINE_MODE", "silent-ping");
        EngineClient::Options options;
        options.heartbeatMs = 100;
        options.heartbeatTimeoutMs = 200;
        EngineClient client(fakeEngine(), options);
        // initialize is answered, then nothing more.
        auto search = client.startSearch({QStringLiteral("/v.mkv"), {}, 8000});
        QTRY_VERIFY_WITH_TIMEOUT(search.isFinished(), 5000);
        QCOMPARE(search.result().error().code, Error::Code::Engine);
        QTRY_VERIFY(!client.isRunning());
    }

    // Against the real SubHunter engine, by hand (network):
    //   OL_REAL_ENGINE="python -m subhunter.engine" OL_REAL_VIDEO=/path/video.mkv tst_engine_client realEngine
    void realEngine()
    {
        const QString command = qEnvironmentVariable("OL_REAL_ENGINE");
        const QString video = qEnvironmentVariable("OL_REAL_VIDEO");
        if (command.isEmpty() || video.isEmpty())
            QSKIP("OL_REAL_ENGINE / OL_REAL_VIDEO not set");
        QStringList parts = QProcess::splitCommand(command);
        EngineClient client(EngineCommand{parts.takeFirst(), parts});
        QSignalSpy results(&client, &ISubtitleEngine::resultsFound);
        QSignalSpy statuses(&client, &ISubtitleEngine::providerStatusChanged);
        QSignalSpy done(&client, &ISubtitleEngine::searchFinished);
        QVERIFY(await(client.startSearch({video, {QStringLiteral("spa")}, 8000}), 30000));
        QTRY_VERIFY_WITH_TIMEOUT(done.count() == 1, 30000);
        int total = 0;
        for (const auto &r : results)
            total += int(r[1].value<QList<SubtitleResult>>().size());
        qInfo() << "providers reported:" << statuses.count() << "results:" << total;
        QVERIFY(total > 0);
        const auto first = results[0][1].value<QList<SubtitleResult>>().first();
        QVERIFY(!first.id.isEmpty() && !first.name.isEmpty() && !first.provider.isEmpty());
        QVERIFY(first.score > 0);
    }

    void environmentReachesTheEngine()
    {
        EngineCommand command = fakeEngine();
        command.environment << QStringLiteral("FAKE_ENGINE_MODE=no-sync");
        EngineClient client(command);
        QVERIFY(await(client.startSearch({QStringLiteral("/v.mkv"), {}, 8000})));
        QVERIFY(!client.canSync());
    }

    void idleEngineIsStopped()
    {
        EngineClient::Options options;
        options.idleShutdownMs = 200;
        EngineClient client(fakeEngine(), options);
        await(client.startSearch({QStringLiteral("/v.mkv"), {}, 8000}));
        QTRY_VERIFY_WITH_TIMEOUT(!client.isRunning(), 3000);
        // And comes back when needed.
        QVERIFY(await(client.startSearch({QStringLiteral("/v.mkv"), {}, 8000})));
    }
};

QTEST_GUILESS_MAIN(TestEngineClient)
#include "tst_engine_client.moc"
