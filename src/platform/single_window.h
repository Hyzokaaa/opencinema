// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QLocalServer>
#include <QObject>
#include <QString>
#include <QVariantMap>

namespace ol {

// "Use a single window": a second start hands what it was asked to open to
// the window already open, over a local socket (a named pipe on Windows),
// and quits. Nothing leaves the computer.

// Where this user's open window listens.
QString singleWindowName();

// Gives the request to a window that is already open. Returns true when one
// took it (then this start should quit). Waits at most timeoutMs; it runs
// at startup, before any window exists.
bool handToOpenWindow(const QString &name, const QVariantMap &request, int timeoutMs = 1000);

// Listens for requests from later starts.
class SingleWindowServer final : public QObject
{
    Q_OBJECT

public:
    explicit SingleWindowServer(QString name, QObject *parent = nullptr);

    // Starts listening; false if another window already does.
    bool listen();
    void close();
    bool isListening() const { return m_server.isListening(); }

Q_SIGNALS:
    void requestReceived(const QVariantMap &request);

private:
    void accept();

    QString m_name;
    QLocalServer m_server;
};

} // namespace ol
