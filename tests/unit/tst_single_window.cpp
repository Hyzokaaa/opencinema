// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "single_window.h"

#include <QScopeGuard>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QThread>
#include <QUuid>

using namespace ol;

namespace {

// A socket file on Unix, a named pipe on Windows.
QString testName(const QTemporaryDir &dir)
{
#ifdef Q_OS_WIN
    Q_UNUSED(dir);
    return QStringLiteral("openlumiere-test-") + QUuid::createUuid().toString(QUuid::WithoutBraces);
#else
    return dir.filePath(QStringLiteral("sock"));
#endif
}

} // namespace

class TestSingleWindow : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void nobodyListening()
    {
        QTemporaryDir dir;
        QVERIFY(!handToOpenWindow(testName(dir), {{QStringLiteral("open"), true}}, 300));
    }

    void theOpenWindowGetsTheRequest()
    {
        QTemporaryDir dir;
        const QString name = testName(dir);
        // The open window lives in its own thread: handing over waits.
        QThread thread;
        auto *server = new SingleWindowServer(name);
        server->moveToThread(&thread);
        connect(&thread, &QThread::finished, server, &QObject::deleteLater);
        thread.start();
        const auto stop = qScopeGuard([&] {
            thread.quit();
            thread.wait();
        });
        bool listening = false;
        QMetaObject::invokeMethod(server, [&] { listening = server->listen(); }, Qt::BlockingQueuedConnection);
        QVERIFY(listening);
        QSignalSpy received(server, &SingleWindowServer::requestReceived);

        const QVariantMap request{{QStringLiteral("file"), QStringLiteral("file:///videos/ep.mkv")},
                                  {QStringLiteral("continue"), false},
                                  {QStringLiteral("open"), false}};
        QVERIFY(handToOpenWindow(name, request));
        QTRY_COMPARE(received.count(), 1);
        QCOMPARE(received.first().at(0).toMap(), request);

        // A second window does not take over while the first listens.
        SingleWindowServer second(name);
        QVERIFY(!second.listen());
    }

    void staleSocketIsReplaced()
    {
#ifdef Q_OS_WIN
        QSKIP("named pipes leave no file behind");
#endif
        QTemporaryDir dir;
        const QString name = testName(dir);
        QFile stale(name); // left by a crash
        QVERIFY(stale.open(QIODevice::WriteOnly));
        stale.close();
        SingleWindowServer server(name);
        QVERIFY(server.listen());
    }
};

QTEST_GUILESS_MAIN(TestSingleWindow)
#include "tst_single_window.moc"
