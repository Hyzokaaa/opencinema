// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "result.h"
#include "settings_schema.h"

#include <QByteArray>
#include <QJsonObject>
#include <QObject>
#include <QStringList>
#include <QVariantMap>

namespace ol {

// Current preference values, always valid against the schema. Knows the
// settings.json format but not where the file lives (see SettingsFile).
class ActionRegistry;

class SettingsStore final : public QObject
{
    Q_OBJECT

public:
    explicit SettingsStore(const SettingsSchema &schema = SettingsSchema::standard(), QObject *parent = nullptr);

    QVariant value(const QString &key) const;
    double doubleValue(const QString &key) const { return value(key).toDouble(); }
    bool boolValue(const QString &key) const { return value(key).toBool(); }
    QString stringValue(const QString &key) const { return value(key).toString(); }

    // Emits changed() only when the stored value actually changes.
    Result<void> set(const QString &key, const QVariant &value);

    // "settings.set" with {key, value}: how the Options dialog changes things.
    Result<void> registerInto(ActionRegistry &registry);

    // Reads settings.json. Unknown keys are dropped and invalid values fall
    // back to their default; each problem is returned as a warning. Fails
    // only when the document is not JSON at all or comes from a newer
    // version (then nothing is changed, so a downgrade cannot wipe it).
    Result<QStringList> loadJson(const QByteArray &json);
    QByteArray toJson() const;

Q_SIGNALS:
    void changed(const QString &key, const QVariant &value);

private:
    static void migrateSubtitleLanguages(QJsonObject &stored);

    const SettingsSchema &m_schema;
    QVariantMap m_values; // every schema key, always
};

} // namespace ol
