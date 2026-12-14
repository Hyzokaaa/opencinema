// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QPointer>
#include <QString>
#include <QUrl>
#include <QVariantMap>
#include <QtQmlIntegration/qqmlintegration.h>

namespace oc {

class IPlayerBackend;
class PlayerState;

// What QML sees of playback. Read-only properties mirroring PlayerState
// plus invokables that delegate to the backend; no domain rules here.
class PlayerVm : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Created by the application")

    Q_PROPERTY(bool hasMedia READ hasMedia NOTIFY hasMediaChanged)
    Q_PROPERTY(bool paused READ paused NOTIFY pausedChanged)
    Q_PROPERTY(double position READ position NOTIFY positionChanged)
    Q_PROPERTY(double duration READ duration NOTIFY durationChanged)
    Q_PROPERTY(QString title READ title NOTIFY titleChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
    Q_PROPERTY(QVariantMap stats READ stats NOTIFY statsChanged)
    // Opaque: only meant to be handed to VideoSurface.backend.
    Q_PROPERTY(QObject *engine READ engine CONSTANT)

public:
    explicit PlayerVm(IPlayerBackend *backend, QObject *parent = nullptr);

    bool hasMedia() const;
    bool paused() const;
    double position() const;
    double duration() const;
    QString title() const;
    QString error() const { return m_error; }
    QVariantMap stats() const;
    QObject *engine() const;

    Q_INVOKABLE void open(const QUrl &url);
    Q_INVOKABLE void stop();
    Q_INVOKABLE void togglePause();
    Q_INVOKABLE void seekRelative(double seconds);
    Q_INVOKABLE void seekAbsolute(double seconds);

Q_SIGNALS:
    void hasMediaChanged();
    void pausedChanged();
    void positionChanged();
    void durationChanged();
    void titleChanged();
    void errorChanged();
    void statsChanged();
    void fileLoaded();
    void endOfFile();

private:
    void setError(const QString &error);

    QPointer<IPlayerBackend> m_backend;
    PlayerState *m_state = nullptr;
    QString m_error;
};

} // namespace oc
