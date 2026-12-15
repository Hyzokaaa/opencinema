// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "json_rpc_peer.h"

#include <QJsonDocument>
#include <QSignalSpy>
#include <QTest>

using namespace ol;

class TestJsonRpcPeer : public QObject
{
    Q_OBJECT

private:
    QList<QJsonObject> m_sent;
    JsonRpcPeer::Writer writer()
    {
        return [this](const QByteArray &line) {
            QVERIFY(line.endsWith('\n'));
            m_sent.append(QJsonDocument::fromJson(line).object());
        };
    }

private Q_SLOTS:
    void init() { m_sent.clear(); }

    void callSendsARequestAndResolves()
    {
        JsonRpcPeer peer(writer());
        auto future = peer.call(QStringLiteral("ping"), {{QStringLiteral("a"), 1}});
        QCOMPARE(m_sent.size(), 1);
        QCOMPARE(m_sent[0].value(QStringLiteral("jsonrpc")).toString(), QStringLiteral("2.0"));
        QCOMPARE(m_sent[0].value(QStringLiteral("method")).toString(), QStringLiteral("ping"));
        const qint64 id = m_sent[0].value(QStringLiteral("id")).toInteger();
        QVERIFY(!future.isFinished());

        peer.receive(QStringLiteral(R"({"jsonrpc":"2.0","id":%1,"result":{"ok":true}})").arg(id).toUtf8() + "\n");
        QVERIFY(future.isFinished());
        QVERIFY(future.result()->toObject().value(QStringLiteral("ok")).toBool());
        QCOMPARE(peer.pendingCount(), 0);
    }

    void errorsKeepTheMessageAndMapCodes()
    {
        JsonRpcPeer peer(writer());
        auto future = peer.call(QStringLiteral("download"));
        peer.receive(R"({"jsonrpc":"2.0","id":1,"error":{"code":-32004,"message":"unknown result"}})" "\n");
        QCOMPARE(future.result().error().code, Error::Code::NotFound);
        QCOMPARE(future.result().error().message, QStringLiteral("unknown result"));
    }

    void linesMaySplitAndMerge()
    {
        JsonRpcPeer peer(writer());
        QSignalSpy notes(&peer, &JsonRpcPeer::notification);
        auto a = peer.call(QStringLiteral("x"));
        auto b = peer.call(QStringLiteral("y"));
        peer.receive(R"({"jsonrpc":"2.0","id":2,"res)");
        peer.receive(R"(ult":2})" "\n" R"({"jsonrpc":"2.0","method":"search.done","params":{"searchId":"s1"}})" "\n"
                     R"({"jsonrpc":"2.0","id":1,"result":1})" "\n");
        QCOMPARE(b.result()->toInt(), 2);
        QCOMPARE(a.result()->toInt(), 1);
        QCOMPARE(notes.count(), 1);
        QCOMPARE(notes[0][0].toString(), QStringLiteral("search.done"));
        QCOMPARE(notes[0][1].toJsonObject().value(QStringLiteral("searchId")).toString(), QStringLiteral("s1"));
    }

    void garbageIsReportedNotFatal()
    {
        JsonRpcPeer peer(writer());
        QSignalSpy errors(&peer, &JsonRpcPeer::protocolError);
        auto f = peer.call(QStringLiteral("x"));
        peer.receive("not json\n{\"jsonrpc\":\"2.0\",\"id\":99,\"result\":0}\n");
        QCOMPARE(errors.count(), 2);
        peer.receive(R"({"jsonrpc":"2.0","id":1,"result":0})" "\n");
        QVERIFY(f.isFinished());
    }

    void failAllResolvesPendingCalls()
    {
        JsonRpcPeer peer(writer());
        auto a = peer.call(QStringLiteral("x"));
        auto b = peer.call(QStringLiteral("y"));
        peer.failAll(Error{Error::Code::Engine, QStringLiteral("crashed")});
        QCOMPARE(a.result().error().message, QStringLiteral("crashed"));
        QCOMPARE(b.result().error().code, Error::Code::Engine);
        QCOMPARE(peer.pendingCount(), 0);
    }
};

QTEST_GUILESS_MAIN(TestJsonRpcPeer)
#include "tst_json_rpc_peer.moc"
