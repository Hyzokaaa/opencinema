// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QHash>
#include <QObject>
#include <QString>
#include <QVariantList>
#include <QtQmlIntegration/qqmlintegration.h>

namespace ol {

class SettingsSchema;
class SettingsStore;

// The Options dialog, generated from SettingsSchema: categories, the
// settings of each, and a search that matches what people type in ANY of
// the app's languages (titles, descriptions, keywords, choice names), so
// "idioma", "language" or "lenguaje" all find the language setting.
// Changes go through the "settings.set" action.
class SettingsVm : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Created by the application")

    // [{id, title}] in display order, only categories with visible settings.
    Q_PROPERTY(QVariantList categories READ categories NOTIFY changed)
    // Bumped when any value changes, so bindings on settings() refresh.
    Q_PROPERTY(int revision READ revision NOTIFY changed)
    // Bumped only when the language changes: lists of settings depend on it,
    // not on every value (rebuilding them would scroll them to the top).
    Q_PROPERTY(int language READ language NOTIFY languageChanged)

public:
    // languageDir holds the compiled translations searched besides English.
    SettingsVm(SettingsStore *store, const SettingsSchema &schema, const QString &languageDir = QStringLiteral(":/i18n"),
               QObject *parent = nullptr);

    QVariantList categories() const;
    int revision() const { return m_revision; }
    int language() const { return m_language; }

    // Visible settings: of one category (empty = all) when query is empty,
    // else every setting matching all words of the query.
    // [{key, title, description, category, categoryTitle, kind ("bool",
    //   "choice", "text", "number"), value, choices: [{value, title}],
    //   restartRequired}]
    Q_INVOKABLE QVariantList settings(const QString &query, const QString &category) const;
    // One value, for UI that follows a setting (bind with `revision`).
    Q_INVOKABLE QVariant value(const QString &key) const;
    // Something in the category (all when empty) is not its default: what
    // "restore defaults" would change. Bind with `revision`.
    Q_INVOKABLE bool customized(const QString &category = {}) const;

    // Lower case, no accents: "Español" → "espanol".
    static QString fold(const QString &text);

Q_SIGNALS:
    void changed();
    void languageChanged();

public:
    // The interface language changed: titles must be read again.
    void notifyLanguageChanged()
    {
        ++m_revision;
        ++m_language;
        Q_EMIT languageChanged();
        Q_EMIT changed();
    }

private:
    QVariantMap describe(const QString &key) const;

    SettingsStore *m_store;
    const SettingsSchema &m_schema;
    QHash<QString, QString> m_searchText; // key → folded text in every language
    int m_revision = 0;
    int m_language = 0;
};

} // namespace ol
