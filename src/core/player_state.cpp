// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "player_state.h"

namespace oc {

void PlayerState::resetMedia()
{
    setHasMedia(false);
    setPosition(0.0);
    setDuration(0.0);
    setMediaTitle({});
    setMediaLocation({});
    setHwdecCurrent({});
    setVideoCodec({});
    setVideoWidth(0);
    setVideoHeight(0);
    setPixelFormat({});
    setEstimatedFps(0.0);
    setDroppedFrames(0);
    setDecoderDroppedFrames(0);
    setTracks({});
}

} // namespace oc
