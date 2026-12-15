// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "json_rpc_peer.h"

#include <QJsonDocument>

namespace ol {

namespace {

// A runaway line (no newline) must not grow without limit.
constexpr qsizetype kMaxLine = 16 * 1024 * 1024;

} // namespace

JsonRpcPeer::JsonRpcPeer(Writer writer, QObject *parent)
    : QObject(parent)
    , m_writer(std::move(writer))
{
}

JsonRpcPeer::~JsonRpcPeer()
{
    failAll(Error{Error::Code::Cancelled, QStringLiteral("connection closed")});
}

Error::Code JsonRpcPeer::codeFor(int rpcCode)
{
    switch (rpcCode) {
    case -32602:
        return Error::Code::InvalidArgument;
    case -32601:
    case -32003:
        return Error::Code::Unsupported;
    case -32004:
        return Error::Code::NotFound;
    default:
        return Error::Code::Engine;
    }
}

QFuture<Result<QJsonValue>> JsonRpcPeer::call(const QString &method, const QJsonObject &params)
{
    const qint64 id = ++m_nextId;
    auto promise = std::make_shared<QPromise<Result<QJsonValue>>>();
    promise->start();
    QFuture<Result<QJsonValue>> future = promise->future();
    m_pending.insert(id, promise);

    QJsonObject msg{{QStringLiteral("jsonrpc"), QStringLiteral("2.0")},
                    {QStringLiteral("id"), id},
                    {QStringLiteral("method"), method}};
    if (!params.isEmpty())
        msg.insert(QStringLiteral("params"), params);
    m_writer(QJsonDocument(msg).toJson(QJsonDocument::Compact) + '\n');
    return future;
}

void JsonRpcPeer::receive(const QByteArray &bytes)
{
    m_buffer.append(bytes);
    qsizetype newline;
    while ((newline = m_buffer.indexOf('\n')) >= 0) {
        const QByteArray line = m_buffer.left(newline).trimmed();
        m_buffer.remove(0, newline + 1);
        if (!line.isEmpty())
            handleLine(line);
    }
    if (m_buffer.size() > kMaxLine) {
        m_buffer.clear();
        Q_EMIT protocolError(QStringLiteral("line too long, dropped"));
    }
}

void JsonRpcPeer::failAll(const Error &error)
{
    const auto pending = std::exchange(m_pending, {});
    for (const auto &promise : pending) {
        promise->addResult(std::unexpected(error));
        promise->finish();
    }
}

void JsonRpcPeer::handleLine(const QByteArray &line)
{
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(line, &parseError);
    if (!doc.isObject()) {
        Q_EMIT protocolError(QStringLiteral("not JSON: %1").arg(QString::fromUtf8(line.left(200))));
        return;
    }
    const QJsonObject msg = doc.object();
    if (msg.contains(QStringLiteral("method"))) {
        // We expose no methods: requests from the engine are not expected.
        if (!msg.contains(QStringLiteral("id")))
            Q_EMIT notification(msg.value(QStringLiteral("method")).toString(),
                                msg.value(QStringLiteral("params")).toObject());
        return;
    }
    const qint64 id = msg.value(QStringLiteral("id")).toInteger(-1);
    const auto promise = m_pending.take(id);
    if (!promise) {
        Q_EMIT protocolError(QStringLiteral("response to unknown id %1").arg(id));
        return;
    }
    if (msg.contains(QStringLiteral("error"))) {
        const QJsonObject error = msg.value(QStringLiteral("error")).toObject();
        promise->addResult(std::unexpected(Error{codeFor(error.value(QStringLiteral("code")).toInt()),
                                                 error.value(QStringLiteral("message")).toString()}));
    } else {
        promise->addResult(msg.value(QStringLiteral("result")));
    }
    promise->finish();
}

} // namespace ol
