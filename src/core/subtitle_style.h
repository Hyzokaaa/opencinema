// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>

namespace ol {

class SettingsStore;

// How text subtitles look (Options › Subtitle appearance). The defaults are
// the engine's own, so nobody's subtitles change until they choose.
// Subtitles with a style of their own (ASS) keep it unless `overrideAss`.
struct SubtitleStyle
{
    enum class Background { None, Translucent, Solid };

    double scale = 1.0;      // 0.5–2.0
    QString font;            // empty: the default sans-serif
    bool bold = false;
    QString color = QStringLiteral("#ffffff");
    double border = 3.0;     // outline width, at 720 lines
    QString borderColor = QStringLiteral("#000000");
    bool shadow = false;
    Background background = Background::None;
    double raise = 0.0;      // 0–40: percent of the height above the bottom
    bool overrideAss = false;

    static SubtitleStyle from(const SettingsStore &settings);
    // One of the keys above.
    static bool isStyleKey(const QString &key);

    friend bool operator==(const SubtitleStyle &, const SubtitleStyle &) = default;
};

} // namespace ol
