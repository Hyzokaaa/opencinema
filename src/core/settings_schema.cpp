// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "settings_schema.h"

#include "i_player_backend.h"

#include <QCoreApplication>

#include <algorithm>

namespace oc {

const SettingsSchema &SettingsSchema::standard()
{
    static const SettingsSchema schema({
        {settings::kVolume, QMetaType::fromType<double>(), 100.0, 0.0, IPlayerBackend::kMaxVolume, {},
         QStringLiteral("audio"), QStringLiteral(QT_TRANSLATE_NOOP("SettingsSchema", "Volume"))},
        {settings::kHwdec, QMetaType::fromType<QString>(), QStringLiteral("auto-safe"), {}, {},
         {QStringLiteral("auto-safe"), QStringLiteral("auto"), QStringLiteral("no")}, QStringLiteral("video"),
         QStringLiteral(QT_TRANSLATE_NOOP("SettingsSchema", "Hardware decoding"))},
        // mpv slang syntax: "spa,eng". Empty: the file's default track.
        {settings::kSubtitleLanguages, QMetaType::fromType<QString>(), QString(), {}, {}, {},
         QStringLiteral("subtitles"), QStringLiteral(QT_TRANSLATE_NOOP("SettingsSchema", "Preferred subtitle languages"))},
        {settings::kResume, QMetaType::fromType<bool>(), true, {}, {}, {}, QStringLiteral("playback"),
         QStringLiteral(QT_TRANSLATE_NOOP("SettingsSchema", "Resume where you left off"))},
        // "" follows the system; applied at the next start.
        {settings::kUiLanguage, QMetaType::fromType<QString>(), QString(), {}, {},
         {QString(), QStringLiteral("en"), QStringLiteral("es")}, QStringLiteral("interface"),
         QStringLiteral(QT_TRANSLATE_NOOP("SettingsSchema", "Language"))},
    });
    return schema;
}

QString SettingDef::displayTitle() const
{
    return QCoreApplication::translate("SettingsSchema", title.toUtf8().constData());
}

SettingsSchema::SettingsSchema(QList<SettingDef> defs)
    : m_defs(std::move(defs))
{
}

std::optional<SettingDef> SettingsSchema::find(const QString &key) const
{
    const auto it = std::ranges::find(m_defs, key, &SettingDef::key);
    if (it == m_defs.end())
        return std::nullopt;
    return *it;
}

Result<QVariant> SettingsSchema::validate(const QString &key, const QVariant &value) const
{
    const auto def = find(key);
    if (!def)
        return fail(Error::Code::NotFound, QStringLiteral("unknown setting %1").arg(key));

    // JSON has one number type and no strict booleans: accept only the
    // conversions that cannot lose meaning.
    const QMetaType from = value.metaType();
    const bool isNumber = from == QMetaType::fromType<double>() || from == QMetaType::fromType<int>()
                          || from == QMetaType::fromType<qlonglong>();
    QVariant converted;
    if (def->type == QMetaType::fromType<double>() && isNumber)
        converted = value.toDouble();
    else if (def->type == QMetaType::fromType<bool>() && from == QMetaType::fromType<bool>())
        converted = value.toBool();
    else if (def->type == QMetaType::fromType<QString>() && from == QMetaType::fromType<QString>())
        converted = value.toString();
    else
        return fail(Error::Code::InvalidArgument, QStringLiteral("%1: expected %2").arg(key, def->type.name()));

    if (def->minimum.isValid() && converted.toDouble() < def->minimum.toDouble())
        return fail(Error::Code::InvalidArgument, QStringLiteral("%1: below %2").arg(key, def->minimum.toString()));
    if (def->maximum.isValid() && converted.toDouble() > def->maximum.toDouble())
        return fail(Error::Code::InvalidArgument, QStringLiteral("%1: above %2").arg(key, def->maximum.toString()));
    if (!def->choices.isEmpty() && !def->choices.contains(converted.toString()))
        return fail(Error::Code::InvalidArgument,
                    QStringLiteral("%1: must be one of %2").arg(key, def->choices.join(QLatin1String(", "))));
    return converted;
}

} // namespace oc
