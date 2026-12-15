// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QLocale>
#include <QStringList>

namespace ol {

class SettingsStore;

// The interface language: the "ui.language" setting, else the system's.
QLocale interfaceLocale(const SettingsStore &settings);

// Preferred subtitle languages as ISO 639-3 codes ("spa"), in order: the
// subtitle language (else the interface's), then the second one if set.
QStringList subtitleLanguages(const SettingsStore &settings);

// ISO 639-3 code of any ISO 639 code ("es", "spa", "ger" → "deu");
// empty when unknown.
QString languageCode3(const QString &code);

// ISO 639-3 and 639-1 codes of each language ("spa", "es"): what track tags
// in video files use, for the player's automatic track choice.
QStringList trackLanguageTags(const QStringList &iso639_3);

} // namespace ol
