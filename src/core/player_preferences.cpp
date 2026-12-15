// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "player_preferences.h"

#include "i_player_backend.h"
#include "languages.h"
#include "player_state.h"
#include "settings_store.h"

namespace ol {

PlayerPreferences::PlayerPreferences(SettingsStore *settings, IPlayerBackend *backend, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
    , m_backend(backend)
{
    m_backend->setVolume(m_settings->doubleValue(settings::kVolume));
    applySubtitleLanguages();
    connect(m_settings, &SettingsStore::changed, this, [this](const QString &key) {
        if (key == settings::kSubtitleLanguage || key == settings::kSubtitleSecondLanguage
            || key == settings::kUiLanguage)
            applySubtitleLanguages();
    });
    connect(m_backend->state(), &PlayerState::volumeChanged, this,
            [this] { m_settings->set(settings::kVolume, m_backend->state()->volume()); });
}

void PlayerPreferences::applySubtitleLanguages()
{
    m_backend->setPreferredSubtitleLanguages(trackLanguageTags(subtitleLanguages(*m_settings)));
}

} // namespace ol
