// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>

namespace oc {

class IPlayerBackend;
class SettingsStore;

// Preferences that follow what the user does while watching: the volume
// they leave is the volume of the next session. (Engine-level preferences
// such as hwdec are passed to the backend when it is created.)
class PlayerPreferences final : public QObject
{
    Q_OBJECT

public:
    // Applies the stored values to the backend right away.
    PlayerPreferences(SettingsStore *settings, IPlayerBackend *backend, QObject *parent = nullptr);

private:
    SettingsStore *m_settings;
    IPlayerBackend *m_backend;
};

} // namespace oc
