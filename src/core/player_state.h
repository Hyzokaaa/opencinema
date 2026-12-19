// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "media.h"

#include <QObject>
#include <QString>

namespace ol {

// Snapshot of what the player is doing. Written only by the backend that
// owns it; everyone else reads it and listens to the notify signals.
// Setters emit only when the value actually changes.
class PlayerState final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool hasMedia READ hasMedia NOTIFY hasMediaChanged)
    Q_PROPERTY(bool paused READ paused NOTIFY pausedChanged)
    Q_PROPERTY(double position READ position NOTIFY positionChanged)
    Q_PROPERTY(double duration READ duration NOTIFY durationChanged)
    Q_PROPERTY(QString mediaTitle READ mediaTitle NOTIFY mediaTitleChanged)
    // Path or URL of the current file, empty when nothing is loaded.
    Q_PROPERTY(QString mediaLocation READ mediaLocation NOTIFY mediaLocationChanged)
    Q_PROPERTY(double volume READ volume NOTIFY volumeChanged)
    Q_PROPERTY(bool muted READ muted NOTIFY mutedChanged)
    Q_PROPERTY(double speed READ speed NOTIFY speedChanged)
    Q_PROPERTY(double subtitleDelay READ subtitleDelay NOTIFY subtitleDelayChanged)
    Q_PROPERTY(double audioDelay READ audioDelay NOTIFY audioDelayChanged)
    Q_PROPERTY(QString hwdecCurrent READ hwdecCurrent NOTIFY videoInfoChanged)
    Q_PROPERTY(QString videoCodec READ videoCodec NOTIFY videoInfoChanged)
    Q_PROPERTY(int videoWidth READ videoWidth NOTIFY videoInfoChanged)
    Q_PROPERTY(int videoHeight READ videoHeight NOTIFY videoInfoChanged)
    Q_PROPERTY(QString pixelFormat READ pixelFormat NOTIFY videoInfoChanged)
    Q_PROPERTY(double estimatedFps READ estimatedFps NOTIFY videoInfoChanged)
    Q_PROPERTY(qint64 droppedFrames READ droppedFrames NOTIFY videoInfoChanged)
    Q_PROPERTY(qint64 decoderDroppedFrames READ decoderDroppedFrames NOTIFY videoInfoChanged)
    Q_PROPERTY(QString engineVersion READ engineVersion NOTIFY engineInfoChanged)
    Q_PROPERTY(QString ffmpegVersion READ ffmpegVersion NOTIFY engineInfoChanged)

public:
    using QObject::QObject;

    bool hasMedia() const { return m_hasMedia; }
    bool paused() const { return m_paused; }
    double position() const { return m_position; }
    double duration() const { return m_duration; }
    QString mediaTitle() const { return m_mediaTitle; }
    QString mediaLocation() const { return m_mediaLocation; }
    double volume() const { return m_volume; }
    bool muted() const { return m_muted; }
    double speed() const { return m_speed; }
    double subtitleDelay() const { return m_subtitleDelay; }
    double audioDelay() const { return m_audioDelay; }
    QString hwdecCurrent() const { return m_hwdecCurrent; }
    QString videoCodec() const { return m_videoCodec; }
    int videoWidth() const { return m_videoWidth; }
    int videoHeight() const { return m_videoHeight; }
    QString pixelFormat() const { return m_pixelFormat; }
    double estimatedFps() const { return m_estimatedFps; }
    qint64 droppedFrames() const { return m_droppedFrames; }
    qint64 decoderDroppedFrames() const { return m_decoderDroppedFrames; }
    QString engineVersion() const { return m_engineVersion; }
    QString ffmpegVersion() const { return m_ffmpegVersion; }
    const TrackList &tracks() const { return m_tracks; }

    void setHasMedia(bool v) { assign(m_hasMedia, v, &PlayerState::hasMediaChanged); }
    void setPaused(bool v) { assign(m_paused, v, &PlayerState::pausedChanged); }
    void setPosition(double v) { assign(m_position, v, &PlayerState::positionChanged); }
    void setDuration(double v) { assign(m_duration, v, &PlayerState::durationChanged); }
    void setMediaTitle(const QString &v) { assign(m_mediaTitle, v, &PlayerState::mediaTitleChanged); }
    void setMediaLocation(const QString &v) { assign(m_mediaLocation, v, &PlayerState::mediaLocationChanged); }
    void setVolume(double v) { assign(m_volume, v, &PlayerState::volumeChanged); }
    void setMuted(bool v) { assign(m_muted, v, &PlayerState::mutedChanged); }
    void setSpeed(double v) { assign(m_speed, v, &PlayerState::speedChanged); }
    void setSubtitleDelay(double v) { assign(m_subtitleDelay, v, &PlayerState::subtitleDelayChanged); }
    void setAudioDelay(double v) { assign(m_audioDelay, v, &PlayerState::audioDelayChanged); }
    void setHwdecCurrent(const QString &v) { assign(m_hwdecCurrent, v, &PlayerState::videoInfoChanged); }
    void setVideoCodec(const QString &v) { assign(m_videoCodec, v, &PlayerState::videoInfoChanged); }
    void setVideoWidth(int v) { assign(m_videoWidth, v, &PlayerState::videoInfoChanged); }
    void setVideoHeight(int v) { assign(m_videoHeight, v, &PlayerState::videoInfoChanged); }
    void setPixelFormat(const QString &v) { assign(m_pixelFormat, v, &PlayerState::videoInfoChanged); }
    void setEstimatedFps(double v) { assign(m_estimatedFps, v, &PlayerState::videoInfoChanged); }
    void setDroppedFrames(qint64 v) { assign(m_droppedFrames, v, &PlayerState::videoInfoChanged); }
    void setDecoderDroppedFrames(qint64 v) { assign(m_decoderDroppedFrames, v, &PlayerState::videoInfoChanged); }
    void setEngineVersion(const QString &v) { assign(m_engineVersion, v, &PlayerState::engineInfoChanged); }
    void setFfmpegVersion(const QString &v) { assign(m_ffmpegVersion, v, &PlayerState::engineInfoChanged); }
    void setTracks(const TrackList &v) { assign(m_tracks, v, &PlayerState::tracksChanged); }

    // Back to "nothing loaded"; keeps engine information.
    void resetMedia();

Q_SIGNALS:
    void hasMediaChanged();
    void pausedChanged();
    void positionChanged();
    void durationChanged();
    void mediaTitleChanged();
    void mediaLocationChanged();
    void volumeChanged();
    void mutedChanged();
    void speedChanged();
    void subtitleDelayChanged();
    void audioDelayChanged();
    void videoInfoChanged();
    void engineInfoChanged();
    void tracksChanged();

private:
    template<typename T>
    void assign(T &field, const T &value, void (PlayerState::*notify)())
    {
        if (field == value)
            return;
        field = value;
        Q_EMIT(this->*notify)();
    }

    bool m_hasMedia = false;
    bool m_paused = false;
    double m_position = 0.0;
    double m_duration = 0.0;
    QString m_mediaTitle;
    QString m_mediaLocation;
    double m_volume = 100.0;
    bool m_muted = false;
    double m_speed = 1.0;
    double m_subtitleDelay = 0.0;
    double m_audioDelay = 0.0;
    QString m_hwdecCurrent;
    QString m_videoCodec;
    int m_videoWidth = 0;
    int m_videoHeight = 0;
    QString m_pixelFormat;
    double m_estimatedFps = 0.0;
    qint64 m_droppedFrames = 0;
    qint64 m_decoderDroppedFrames = 0;
    QString m_engineVersion;
    QString m_ffmpegVersion;
    TrackList m_tracks;
};

} // namespace ol
