// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "media.h"
#include "picture_settings.h"
#include "result.h"
#include "subtitle_style.h"

#include <QFuture>
#include <QObject>
#include <QVariant>
#include <QVariantList>

namespace ol {

class PlayerState;

// Playback engine as seen from core and the view-models. Implemented by
// MpvBackend in production and FakePlayerBackend in tests. Every call
// returns immediately; results arrive through futures, signals and state().
class IPlayerBackend : public QObject
{
    Q_OBJECT

public:
    static constexpr double kMaxVolume = 130.0;

    using QObject::QObject;
    ~IPlayerBackend() override = default;

    virtual PlayerState *state() const = 0;

    // Resolves when the file is loaded, or with the reason it could not be.
    // A newer load() cancels the pending one (Error::Code::Cancelled).
    virtual QFuture<Result<void>> load(const MediaSource &source) = 0;
    virtual void stop() = 0;
    virtual void setPaused(bool paused) = 0;
    // At or past the end, the file ends (endOfFile), paused or not.
    virtual void seek(double value, SeekMode mode) = 0;
    // id < 0 disables the track type.
    virtual void selectTrack(TrackType type, int id) = 0;
    // Percent, 0–kMaxVolume. Callers clamp; the backend applies as given.
    virtual void setVolume(double percent) = 0;
    virtual void setMuted(bool muted) = 0;
    virtual void setSpeed(double factor) = 0;
    // Seconds; positive shows subtitles later.
    virtual void setSubtitleDelay(double seconds) = 0;
    // Seconds; positive plays the sound later.
    virtual void setAudioDelay(double seconds) = 0;
    // Aspect, zoom, rotation and colour of the picture.
    virtual void setPicture(const PictureSettings &picture) = 0;
    // Applies at once, also to the subtitle on screen.
    virtual void setSubtitleStyle(const SubtitleStyle &style) = 0;
    // Track language tags preferred when a file picks its subtitle track
    // ("spa", "es"…), first match wins. Applies to files opened afterwards.
    virtual void setPreferredSubtitleLanguages(const QStringList &tags) = 0;
    // Adds an external subtitle file to the current media and selects it.
    virtual void addSubtitle(const MediaSource &source) = 0;
    // Writes the current frame to `path` as the video has it: its own
    // resolution, no subtitles, no OSD. The format follows the extension.
    virtual QFuture<Result<void>> saveFrame(const QString &path) = 0;

    // Escape hatch to the engine, confined to "advanced" features.
    virtual QFuture<Result<QVariant>> rawCommand(const QVariantList &args) = 0;

Q_SIGNALS:
    void fileLoaded();
    void endOfFile();
    void playbackFailed(const QString &message);
};

} // namespace ol
