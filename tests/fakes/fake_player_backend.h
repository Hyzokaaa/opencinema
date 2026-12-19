// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "i_player_backend.h"

#include <QList>
#include <QVariantList>

namespace ol {

// In-memory IPlayerBackend for tests. Loads succeed immediately unless the
// URL contains "missing"; time only moves when the test calls advance().
class FakePlayerBackend final : public IPlayerBackend
{
    Q_OBJECT

public:
    static constexpr double kDuration = 120.0;

    explicit FakePlayerBackend(QObject *parent = nullptr);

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
    void setAudioDelay(double seconds) override;
    void setPicture(const PictureSettings &picture) override { lastPicture = picture; }
    PictureSettings lastPicture;
    void setSubtitleStyle(const SubtitleStyle &style) override { lastSubtitleStyle = style; ++subtitleStyles; }
    SubtitleStyle lastSubtitleStyle;
    int subtitleStyles = 0;
    void addSubtitle(const MediaSource &source) override;
    // Writes a small file at `path`, or fails when `failFrames` is set.
    QFuture<Result<void>> saveFrame(const QString &path) override;
    bool failFrames = false;
    void setPreferredSubtitleLanguages(const QStringList &tags) override { m_subtitleTags = tags; }
    const QStringList &preferredSubtitleLanguages() const { return m_subtitleTags; }
    QFuture<Result<QVariant>> rawCommand(const QVariantList &args) override;

    // Test controls.
    void advance(double seconds);
    int loadCount() const { return m_loadCount; }
    const QList<QVariantList> &rawCommands() const { return m_rawCommands; }

private:
    PlayerState *m_state = nullptr;
    int m_loadCount = 0;
    QStringList m_subtitleTags;
    QList<QVariantList> m_rawCommands;
};

} // namespace ol
