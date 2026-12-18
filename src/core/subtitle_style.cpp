// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "subtitle_style.h"

#include "settings_schema.h"
#include "settings_store.h"

namespace ol {

SubtitleStyle SubtitleStyle::from(const SettingsStore &s)
{
    SubtitleStyle style;
    style.scale = s.doubleValue(settings::kSubtitleSize) / 100.0;
    style.font = s.stringValue(settings::kSubtitleFont);
    style.bold = s.boolValue(settings::kSubtitleBold);
    style.color = s.stringValue(settings::kSubtitleColor);
    const QString border = s.stringValue(settings::kSubtitleBorder);
    style.border = border == QLatin1String("none")    ? 0.0
                   : border == QLatin1String("thin")  ? 1.5
                   : border == QLatin1String("thick") ? 5.0
                                                      : 3.0;
    style.borderColor = s.stringValue(settings::kSubtitleBorderColor);
    style.shadow = s.boolValue(settings::kSubtitleShadow);
    const QString background = s.stringValue(settings::kSubtitleBackground);
    style.background = background == QLatin1String("translucent") ? Background::Translucent
                       : background == QLatin1String("solid")      ? Background::Solid
                                                                   : Background::None;
    style.raise = s.doubleValue(settings::kSubtitleRaise);
    style.overrideAss = s.boolValue(settings::kSubtitleOverrideAss);
    return style;
}

bool SubtitleStyle::isStyleKey(const QString &key)
{
    return key.startsWith(QLatin1String("subtitleStyle."));
}

} // namespace ol
