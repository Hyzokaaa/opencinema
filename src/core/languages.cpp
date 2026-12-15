// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "languages.h"

#include "settings_store.h"

namespace ol {

namespace {

// Qt knows Norwegian only as Bokmål ("nob", "nb"); subtitle sites and
// most files say "nor" / "no", so that is the code used here.
QLocale::Language toLanguage(const QString &code)
{
    if (code == QLatin1String("nor") || code == QLatin1String("no"))
        return QLocale::NorwegianBokmal;
    return QLocale::codeToLanguage(code);
}

QString part3(QLocale::Language language)
{
    if (language == QLocale::NorwegianBokmal)
        return QStringLiteral("nor");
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
    QString first = settings.stringValue(settings::kSubtitleLanguage);
    if (first.isEmpty()) {
        first = part3(interfaceLocale(settings).language());
        if (first.isEmpty())
            first = QStringLiteral("eng");
    }
    QStringList out{first};
    if (const QString second = settings.stringValue(settings::kSubtitleSecondLanguage);
        !second.isEmpty() && second != first)
        out << second;
    return out;
}

QString languageCode3(const QString &code)
{
    return part3(toLanguage(code.trimmed()));
}

QStringList trackLanguageTags(const QStringList &iso639_3)
{
    QStringList out;
    for (const QString &code : iso639_3) {
        out << code;
        const QLocale::Language language = toLanguage(code);
        if (language == QLocale::NorwegianBokmal)
            out << QStringLiteral("no") << QStringLiteral("nob");
        if (const QString two = QLocale::languageToCode(language, QLocale::ISO639Part1); !two.isEmpty())
            out << two;
        // Files also use the bibliographic form ("fre", "ger").
        if (const QString b = QLocale::languageToCode(language, QLocale::ISO639Part2B); !b.isEmpty() && b != code)
            out << b;
    }
    out.removeDuplicates();
    return out;
}

} // namespace ol
