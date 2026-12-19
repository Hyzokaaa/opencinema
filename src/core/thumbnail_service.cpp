// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "thumbnail_service.h"

#include "player_state.h"
#include "settings_schema.h"
#include "settings_store.h"

#include <QUrl>

#include <algorithm>

namespace ol {

ThumbnailService::ThumbnailService(IThumbnailer *thumbnailer, const PlayerState *state, SettingsStore *settings,
                                   QObject *parent)
    : QObject(parent)
    , m_thumbnailer(thumbnailer)
    , m_state(state)
    , m_settings(settings)
{
    if (m_thumbnailer)
        connect(m_thumbnailer, &IThumbnailer::ready, this, &ThumbnailService::ready);
    connect(m_state, &PlayerState::mediaLocationChanged, this, &ThumbnailService::follow);
    // Known once the file is open: is there a picture at all?
    connect(m_state, &PlayerState::videoInfoChanged, this, &ThumbnailService::follow);
    connect(m_settings, &SettingsStore::changed, this, [this](const QString &key) {
        if (key == settings::kThumbnails)
            follow();
    });
    follow();
}

void ThumbnailService::follow()
{
    QString location = m_state->mediaLocation();
    if (location.startsWith(QLatin1String("file://")))
        location = QUrl(location).toLocalFile();
    const bool local = !location.isEmpty() && !location.contains(QLatin1String("://"));
    const bool wanted = m_thumbnailer && m_settings->boolValue(settings::kThumbnails) && local
                        && m_state->videoWidth() > 0;
    const QString source = wanted ? location : QString();
    if (source == m_source)
        return;
    m_source = source;
    if (m_thumbnailer)
        m_thumbnailer->setSource(source);
    Q_EMIT availableChanged();
}

void ThumbnailService::request(double seconds)
{
    if (available())
        m_thumbnailer->request(std::max(0.0, seconds));
}

} // namespace ol
