// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "result.h"

#include <QObject>

namespace oc {

class ActionRegistry;
class IPlayerBackend;
class Osd;

// Registers the playback actions (pause, seek, volume, speed, tracks) and
// owns their rules: limits, step sizes, cycling order, OSD wording.
class PlaybackActions final : public QObject
{
    Q_OBJECT

public:
    static constexpr double kMinSpeed = 0.25;
    static constexpr double kMaxSpeed = 4.0;

    PlaybackActions(IPlayerBackend *backend, Osd *osd, QObject *parent = nullptr);

    // Fails if any id is already taken.
    Result<void> registerInto(ActionRegistry &registry);

private:
    void stepVolume(double delta);
    void toggleMute();
    void stepSpeed(double delta);
    void setSpeed(double factor);
    void cycleAudio();
    void cycleSubtitle();
    bool hasMedia() const;

    IPlayerBackend *m_backend;
    Osd *m_osd;
    // Last value we asked for. Engine state arrives asynchronously, so fast
    // repeats (mouse wheel) must build on our own target, not on state.
    double m_targetVolume;
    double m_targetSpeed;
};

} // namespace oc
