// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QPointer>
#include <QString>
#include <QVariantList>
#include <QVariantMap>
#include <QtQmlIntegration/qqmlintegration.h>

namespace ol {

class IPlayerBackend;
class PlayerState;

// What QML sees of playback: read-only properties mirroring PlayerState.
// User commands go through ActionsVm (ActionRegistry), not through here.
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
    Q_PROPERTY(double volume READ volume NOTIFY volumeChanged)
    Q_PROPERTY(double maxVolume READ maxVolume CONSTANT)
    Q_PROPERTY(bool muted READ muted NOTIFY mutedChanged)
    Q_PROPERTY(double speed READ speed NOTIFY speedChanged)
    Q_PROPERTY(double subtitleDelay READ subtitleDelay NOTIFY subtitleDelayChanged)
    Q_PROPERTY(double audioDelay READ audioDelay NOTIFY audioDelayChanged)
    // [{id, label, shortName, codec, external, selected}], sorted by id.
    Q_PROPERTY(QVariantList audioTracks READ audioTracks NOTIFY tracksChanged)
    Q_PROPERTY(QVariantList subtitleTracks READ subtitleTracks NOTIFY tracksChanged)
    // Short name of the selected track ("JA"), "" when none or unknown.
    Q_PROPERTY(QString audioShortName READ audioShortName NOTIFY tracksChanged)
    Q_PROPERTY(QString subtitleShortName READ subtitleShortName NOTIFY tracksChanged)
    Q_PROPERTY(bool subtitleSelected READ subtitleSelected NOTIFY tracksChanged)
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
    double volume() const;
    double maxVolume() const;
    bool muted() const;
    double speed() const;
    double subtitleDelay() const;
    double audioDelay() const;
    QVariantList audioTracks() const;
    QVariantList subtitleTracks() const;
    QString audioShortName() const;
    QString subtitleShortName() const;
    bool subtitleSelected() const;
    QVariantMap stats() const;
    QObject *engine() const;
    // Suggested file name for the frame on screen ("Film 00-12-34.png").
    Q_INVOKABLE QString frameFileName() const;

Q_SIGNALS:
    void hasMediaChanged();
    void pausedChanged();
    void positionChanged();
    void durationChanged();
    void titleChanged();
    void errorChanged();
    void volumeChanged();
    void mutedChanged();
    void speedChanged();
    void subtitleDelayChanged();
    void audioDelayChanged();
    void tracksChanged();
    void statsChanged();
    void fileLoaded();
    void endOfFile();

private:
    void setError(const QString &error);

    QPointer<IPlayerBackend> m_backend;
    PlayerState *m_state = nullptr;
    QString m_error;
};

} // namespace ol
