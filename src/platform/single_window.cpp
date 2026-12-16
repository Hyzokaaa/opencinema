// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "single_window.h"

#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalSocket>
#include <QLoggingCategory>
#include <QStandardPaths>

Q_LOGGING_CATEGORY(lcSingleWindow, "ol.window")

namespace ol {

namespace {

constexpr qint64 kMaxRequest = 64 * 1024;

} // namespace

QString singleWindowName()
{
#ifdef Q_OS_WIN
    // Named pipes are machine-wide: one per user.
    return QStringLiteral("openlumiere-") + qEnvironmentVariable("USERNAME");
#else
    // In a Flatpak sandbox only this folder is shared by every start of the
    // app; elsewhere the user's runtime folder (or /tmp) is private enough.
    const QString runtime = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (const QString app = qEnvironmentVariable("FLATPAK_ID"); !app.isEmpty() && !runtime.isEmpty())
        return runtime + QStringLiteral("/app/") + app + QStringLiteral("/single-window");
    if (!runtime.isEmpty())
        return runtime + QStringLiteral("/openlumiere-single-window");
    return QStringLiteral("openlumiere-single-window");
#endif
}

bool handToOpenWindow(const QString &name, const QVariantMap &request, int timeoutMs)
{
    QLocalSocket socket;
    socket.connectToServer(name);
    if (!socket.waitForConnected(timeoutMs))
        return false; // no open window
    socket.write(QJsonDocument(QJsonObject::fromVariantMap(request)).toJson(QJsonDocument::Compact) + '\n');
    if (!socket.waitForBytesWritten(timeoutMs))
        return false;
    // The window answers once it has the request.
    if (!socket.waitForReadyRead(timeoutMs) || !socket.readLine().startsWith("ok"))
        return false;
    socket.disconnectFromServer();
    return true;
}

SingleWindowServer::SingleWindowServer(QString name, QObject *parent)
    : QObject(parent)
    , m_name(std::move(name))
    , m_server(this) // a child: moves with this object to another thread
{
    m_server.setSocketOptions(QLocalServer::UserAccessOption);
    connect(&m_server, &QLocalServer::newConnection, this, &SingleWindowServer::accept);
}

bool SingleWindowServer::listen()
{
    if (m_server.isListening())
        return true;
    // Asked first: listening with access options replaces the socket file,
    // which would take the name from a window that still uses it.
    QLocalSocket probe;
    probe.connectToServer(m_name);
    if (probe.waitForConnected(200)) {
        probe.disconnectFromServer();
        qCInfo(lcSingleWindow) << "another window already listens";
        return false;
    }
    // Nobody answers: a socket file left by a crash can go.
    QLocalServer::removeServer(m_name);
    const bool ok = m_server.listen(m_name);
    if (!ok)
        qCWarning(lcSingleWindow).noquote() << "cannot listen:" << m_server.errorString();
    return ok;
}

void SingleWindowServer::close()
{
    m_server.close();
}

void SingleWindowServer::accept()
{
    while (QLocalSocket *socket = m_server.nextPendingConnection()) {
        connect(socket, &QLocalSocket::disconnected, socket, &QObject::deleteLater);
        connect(socket, &QLocalSocket::readyRead, this, [this, socket] {
            if (socket->bytesAvailable() > kMaxRequest) {
                socket->abort();
                return;
            }
            if (!socket->canReadLine())
                return;
            const QJsonDocument doc = QJsonDocument::fromJson(socket->readLine());
            socket->write("ok\n");
            socket->flush();
            if (doc.isObject())
                Q_EMIT requestReceived(doc.object().toVariantMap());
        });
    }
}

} // namespace ol
