// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "result.h"

#include <QList>
#include <QMetaType>
#include <QString>
#include <QStringList>
#include <QVariant>

#include <optional>

namespace oc {

// Keys of the standard schema.
namespace settings {
inline const QString kVolume = QStringLiteral("audio.volume");
inline const QString kHwdec = QStringLiteral("video.hwdec");
inline const QString kSubtitleLanguages = QStringLiteral("subtitles.preferredLanguages");
inline const QString kResume = QStringLiteral("playback.resume");
inline const QString kUiLanguage = QStringLiteral("ui.language");
} // namespace settings

// One preference, declared once: type, default, limits and where it shows up
// in the (future, generated) settings UI.
struct SettingDef
{
    QString key;
    QMetaType type;
    QVariant defaultValue;
    QVariant minimum;     // numbers only; invalid = no limit
    QVariant maximum;
    QStringList choices;  // strings only; empty = free text
    QString category;     // "audio", "video"… for the settings UI
    QString title;        // English; shown through displayTitle()

    QString displayTitle() const;
};

class SettingsSchema
{
public:
    // Bumped when stored keys change meaning; SettingsStore migrates.
    static constexpr int kVersion = 1;

    static const SettingsSchema &standard();

    explicit SettingsSchema(QList<SettingDef> defs);

    const QList<SettingDef> &all() const { return m_defs; }
    std::optional<SettingDef> find(const QString &key) const;

    // Converts to the declared type and checks limits. Numbers out of range
    // and unknown choices are rejected, never clamped silently.
    Result<QVariant> validate(const QString &key, const QVariant &value) const;

private:
    QList<SettingDef> m_defs;
};

} // namespace oc
