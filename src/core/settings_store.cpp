// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "settings_store.h"

#include "action_registry.h"

#include <QJsonDocument>
#include <QLoggingCategory>
#include <QJsonObject>

namespace oc {

namespace {

const QString kVersionKey = QStringLiteral("schemaVersion");
const QString kValuesKey = QStringLiteral("settings");

} // namespace

SettingsStore::SettingsStore(const SettingsSchema &schema, QObject *parent)
    : QObject(parent)
    , m_schema(schema)
{
    for (const SettingDef &def : m_schema.all())
        m_values.insert(def.key, def.defaultValue);
}

QVariant SettingsStore::value(const QString &key) const
{
    return m_values.value(key);
}

Result<void> SettingsStore::set(const QString &key, const QVariant &value)
{
    auto checked = m_schema.validate(key, value);
    if (!checked)
        return std::unexpected(checked.error());
    if (m_values.value(key) == *checked)
        return {};
    m_values.insert(key, *checked);
    Q_EMIT changed(key, *checked);
    return {};
}

Result<QStringList> SettingsStore::loadJson(const QByteArray &json)
{
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(json, &parseError);
    if (!doc.isObject())
        return fail(Error::Code::InvalidArgument, QStringLiteral("settings.json: %1").arg(parseError.errorString()));

    const QJsonObject root = doc.object();
    const int version = root.value(kVersionKey).toInt(0);
    if (version > SettingsSchema::kVersion)
        return fail(Error::Code::Unsupported,
                    QStringLiteral("settings.json is from a newer version (%1 > %2)")
                        .arg(version)
                        .arg(SettingsSchema::kVersion));
    // Migrations from older versions go here, oldest first.

    QStringList warnings;
    const QJsonObject stored = root.value(kValuesKey).toObject();
    for (auto it = stored.begin(); it != stored.end(); ++it) {
        if (!m_schema.find(it.key())) {
            warnings << QStringLiteral("unknown setting %1 ignored").arg(it.key());
            continue;
        }
        if (auto r = set(it.key(), it.value().toVariant()); !r)
            warnings << r.error().message + QStringLiteral(" (default kept)");
    }
    return warnings;
}

Result<void> SettingsStore::registerInto(ActionRegistry &registry)
{
    return registry.add({QStringLiteral("settings.set"), QStringLiteral(QT_TR_NOOP("Change a setting")),
                         [this](const QVariant &arg) {
                             const QVariantMap m = arg.toMap();
                             if (auto r = set(m.value(QStringLiteral("key")).toString(), m.value(QStringLiteral("value"))); !r)
                                 qWarning().noquote() << "settings.set:" << r.error().message;
                         },
                         {}, staticMetaObject.className()});
}

QByteArray SettingsStore::toJson() const
{
    QJsonObject values;
    for (const SettingDef &def : m_schema.all())
        values.insert(def.key, QJsonValue::fromVariant(m_values.value(def.key)));
    QJsonObject root;
    root.insert(kVersionKey, SettingsSchema::kVersion);
    root.insert(kValuesKey, values);
    return QJsonDocument(root).toJson(QJsonDocument::Indented);
}

} // namespace oc
