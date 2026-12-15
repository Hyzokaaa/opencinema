// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>

namespace ol {

class IPlayerBackend;
class SettingsStore;

// Preferences applied to the player: the volume they leave is the volume of
// the next session; subtitle track choice follows the preferred languages
// (the interface language by default). Engine-level ones such as hwdec are
// passed to the backend when it is created.
class PlayerPreferences final : public QObject
{
    Q_OBJECT

public:
    // Applies the stored values to the backend right away.
    PlayerPreferences(SettingsStore *settings, IPlayerBackend *backend, QObject *parent = nullptr);

private:
    void applySubtitleLanguages();

    SettingsStore *m_settings;
    IPlayerBackend *m_backend;
};

} // namespace ol
