// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "result.h"

#include <QByteArray>
#include <QFuture>
#include <QHash>
#include <QJsonObject>
#include <QJsonValue>
#include <QObject>
#include <QPromise>

#include <functional>
#include <memory>

namespace ol {

// JSON-RPC 2.0 client over newline-delimited JSON. Transport-agnostic: feed
// it bytes with receive(), it writes through the writer function. Requests
// resolve with the result or an Error (the engine's message kept).
class JsonRpcPeer final : public QObject
{
    Q_OBJECT

public:
    using Writer = std::function<void(const QByteArray &line)>;

    explicit JsonRpcPeer(Writer writer, QObject *parent = nullptr);
    ~JsonRpcPeer() override;

    QFuture<Result<QJsonValue>> call(const QString &method, const QJsonObject &params = {});
    void receive(const QByteArray &bytes);
    // The other side went away: every pending call fails with this error.
    void failAll(const Error &error);
    int pendingCount() const { return int(m_pending.size()); }

    // JSON-RPC error code → our error kinds.
    static Error::Code codeFor(int rpcCode);

Q_SIGNALS:
    void notification(const QString &method, const QJsonObject &params);
    // A line that was not valid protocol (logged by the owner).
    void protocolError(const QString &message);

private:
    void handleLine(const QByteArray &line);

    Writer m_writer;
    QByteArray m_buffer;
    qint64 m_nextId = 0;
    QHash<qint64, std::shared_ptr<QPromise<Result<QJsonValue>>>> m_pending;
};

} // namespace ol
