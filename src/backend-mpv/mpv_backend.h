// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "i_player_backend.h"

#include <QPromise>
#include <QTimer>

#include <memory>
#include <optional>

namespace ol {

class MpvHandle;
class PlayerState;

// IPlayerBackend on top of libmpv.
class MpvBackend final : public IPlayerBackend
{
    Q_OBJECT

public:
    struct Options
    {
        QString hwdec = QStringLiteral("auto-safe");
        // vo=null/ao=null, no render context: tests and --self-test.
        bool headless = false;
        // mpv_request_log_messages level: warn, info, v, debug.
        QByteArray logLevel = "warn";
    };

    static Result<std::unique_ptr<MpvBackend>> create(const Options &options, QObject *parent = nullptr);
    ~MpvBackend() override;

    PlayerState *state() const override { return m_state; }
    QFuture<Result<void>> load(const MediaSource &source) override;
    void stop() override;
    void setPaused(bool paused) override;
    void seek(double value, SeekMode mode) override;
    void selectTrack(TrackType type, int id) override;
    void setVolume(double percent) override;
    void setMuted(bool muted) override;
    void setSpeed(double factor) override;
    void setSubtitleDelay(double seconds) override;
    void setSubtitleStyle(const SubtitleStyle &style) override;
    void setAudioDelay(double seconds) override;
    void setPicture(const PictureSettings &picture) override;
    // Percent of the picture's height covered at the bottom (the control
    // bar in fullscreen): subtitles rise above it, on top of their height.
    void setSubtitleCover(int percent);
    void addSubtitle(const MediaSource &source) override;
    QFuture<Result<void>> saveFrame(const QString &path) override;
    void setPreferredSubtitleLanguages(const QStringList &tags) override;
    QFuture<Result<QVariant>> rawCommand(const QVariantList &args) override;

    // For MpvVideoItem only (same layer).
    std::shared_ptr<MpvHandle> handle() const { return m_mpv; }

private:
    MpvBackend(std::shared_ptr<MpvHandle> mpv, bool waitForRenderContext, QObject *parent);

    void issueLoad(const MediaSource &source);
    void finishLoad(Result<void> result);
    void onPropertyChanged(const QByteArray &name, const QVariant &value);
    void onEndFile(int reason, int error);
    void onRenderContextReady();
    void flushPosition();
    void reportEnd();
    void setWithFallback(const char *name, const char *oldName, const QVariant &value);

    std::shared_ptr<MpvHandle> m_mpv;
    PlayerState *m_state = nullptr;

    bool m_waitForRenderContext = false;
    bool m_renderReady = false;
    std::optional<MediaSource> m_queuedLoad;
    QString m_loadingLocation; // last loadfile, reported at FILE_LOADED
    std::shared_ptr<QPromise<Result<void>>> m_pendingLoad;

    // time-pos arrives many times per second; the UI gets at most ~30 Hz.
    QTimer m_positionTimer;
    double m_latestPosition = 0.0;
    bool m_endReported = false; // once per arrival at the end
    double m_subtitleRaise = 0.0; // the user's height, percent
    int m_subtitleCover = 0;      // see setSubtitleCover
    void applySubtitlePosition();
    quint64 m_loads = 0;        // load() calls, to drop answers for an older file
};

} // namespace ol
