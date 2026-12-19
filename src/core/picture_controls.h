// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "picture_settings.h"
#include "result.h"

#include <QObject>

namespace ol {

class ActionRegistry;
class IPlayerBackend;
class Osd;

// Aspect, zoom, fill, rotation, brightness, contrast and saturation. They
// stay from one file to the next while the app is open (a series shares
// its shape), and start as the video is at each launch: nothing is saved.
//
// Actions: "video.aspect" (a ratio, "" for the video's own),
// "video.aspectCycle", "video.zoomStep" (steps of 10 %), "video.fill",
// "video.rotate" (90° clockwise), "video.brightnessStep",
// "video.contrastStep", "video.saturationStep", "video.resetPicture".
class PictureControls final : public QObject
{
    Q_OBJECT

public:
    static const QStringList &aspects(); // "", "16:9", "4:3", "2.35:1", "1.85:1"

    PictureControls(IPlayerBackend *backend, Osd *osd, QObject *parent = nullptr);

    const PictureSettings &picture() const { return m_picture; }
    Result<void> registerInto(ActionRegistry &registry);

Q_SIGNALS:
    void changed();

private:
    void apply(const PictureSettings &next, const QString &message);

    IPlayerBackend *m_backend;
    Osd *m_osd;
    PictureSettings m_picture;
};

} // namespace ol
