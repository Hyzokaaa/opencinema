// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "languages.h"

#include "settings_store.h"

namespace oc {

namespace {

QString part3(QLocale::Language language)
{
    return language == QLocale::AnyLanguage || language == QLocale::C
               ? QString()
               : QLocale::languageToCode(language, QLocale::ISO639Part3);
}

} // namespace

QLocale interfaceLocale(const SettingsStore &settings)
{
    const QString chosen = settings.stringValue(settings::kUiLanguage);
    return chosen.isEmpty() ? QLocale() : QLocale(chosen);
}

QStringList subtitleLanguages(const SettingsStore &settings)
{
    QStringList out;
    const QStringList configured =
        settings.stringValue(settings::kSubtitleLanguages).split(QLatin1Char(','), Qt::SkipEmptyParts);
    for (const QString &code : configured)
        if (const QString c = part3(QLocale::codeToLanguage(code.trimmed())); !c.isEmpty() && !out.contains(c))
            out << c;
    if (out.isEmpty()) {
        const QString c = part3(interfaceLocale(settings).language());
        out << (c.isEmpty() ? QStringLiteral("eng") : c);
    }
    return out;
}

QStringList trackLanguageTags(const QStringList &iso639_3)
{
    QStringList out;
    for (const QString &code : iso639_3) {
        out << code;
        const QLocale::Language language = QLocale::codeToLanguage(code);
        if (const QString two = QLocale::languageToCode(language, QLocale::ISO639Part1); !two.isEmpty())
            out << two;
        // Files also use the bibliographic form ("fre", "ger").
        if (const QString b = QLocale::languageToCode(language, QLocale::ISO639Part2B); !b.isEmpty() && b != code)
            out << b;
    }
    out.removeDuplicates();
    return out;
}

} // namespace oc
