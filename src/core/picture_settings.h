// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>

namespace ol {

// How the picture is shown: what the right-click menu's Video submenu
// changes. The defaults show the video as it is.
struct PictureSettings
{
    QString aspect;      // "16:9", "4:3"…; empty: the video's own
    double zoom = 0;     // steps of 10 %: 1.0 → +10 %
    bool fill = false;   // fill the window, cropping what does not fit (black bars)
    int rotation = 0;    // 0, 90, 180 or 270, clockwise
    int brightness = 0;  // -100..100
    int contrast = 0;    // -100..100
    int saturation = 0;  // -100..100

    bool isDefault() const { return *this == PictureSettings{}; }
    friend bool operator==(const PictureSettings &, const PictureSettings &) = default;
};

} // namespace ol
