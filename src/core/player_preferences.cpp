// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "player_preferences.h"

#include "i_player_backend.h"
#include "action_registry.h"
#include "languages.h"
#include "osd.h"
#include "player_state.h"
#include "settings_schema.h"
#include "settings_store.h"

#include <algorithm>

namespace ol {

PlayerPreferences::PlayerPreferences(SettingsStore *settings, IPlayerBackend *backend, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
    , m_backend(backend)
{
    m_backend->setVolume(m_settings->doubleValue(settings::kVolume));
    applySubtitleLanguages();
    m_backend->setSubtitleStyle(SubtitleStyle::from(*m_settings));
    connect(m_settings, &SettingsStore::changed, this, [this](const QString &key) {
        if (key == settings::kSubtitleLanguage || key == settings::kSubtitleSecondLanguage
            || key == settings::kUiLanguage)
            applySubtitleLanguages();
        else if (SubtitleStyle::isStyleKey(key))
            m_backend->setSubtitleStyle(SubtitleStyle::from(*m_settings));
    });
    connect(m_backend->state(), &PlayerState::volumeChanged, this,
            [this] { m_settings->set(settings::kVolume, m_backend->state()->volume()); });
}

Result<void> PlayerPreferences::registerInto(ActionRegistry &registry, Osd *osd)
{
    Action action{QStringLiteral("subtitles.sizeStep"), QStringLiteral(QT_TR_NOOP("Subtitle size")),
                  [this, osd](const QVariant &arg) {
                      const double size = m_settings->doubleValue(settings::kSubtitleSize) + arg.toDouble();
                      const auto def = SettingsSchema::standard().find(settings::kSubtitleSize);
                      const double clamped = std::clamp(size, def->minimum.toDouble(), def->maximum.toDouble());
                      (void)m_settings->set(settings::kSubtitleSize, clamped);
                      if (osd)
                          osd->show(tr("Subtitle size: %1 %").arg(qRound(clamped)));
                  },
                  {}};
    action.context = staticMetaObject.className();
    return registry.add(action);
}

void PlayerPreferences::applySubtitleLanguages()
{
    m_backend->setPreferredSubtitleLanguages(trackLanguageTags(subtitleLanguages(*m_settings)));
}

} // namespace ol
