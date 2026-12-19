// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "i_thumbnailer.h"

#include <QObject>

namespace ol {

class PlayerState;
class SettingsStore;

// Thumbnails on the progress bar: of local video files only (not streams,
// not music), when Options allows them ("playback.thumbnails").
class ThumbnailService final : public QObject
{
    Q_OBJECT

public:
    // `thumbnailer` may be null: then there are none.
    ThumbnailService(IThumbnailer *thumbnailer, const PlayerState *state, SettingsStore *settings,
                     QObject *parent = nullptr);

    // There can be thumbnails of what is playing.
    bool available() const { return !m_source.isEmpty(); }
    void request(double seconds);

Q_SIGNALS:
    void availableChanged();
    void ready(const ol::Thumbnail &thumbnail);

private:
    void follow();

    IThumbnailer *m_thumbnailer;
    const PlayerState *m_state;
    SettingsStore *m_settings;
    QString m_source;
};

} // namespace ol
