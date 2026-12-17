// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "result.h"

#include <QObject>
#include <QString>

namespace ol {

class ActionRegistry;
class IPlayerBackend;
class Osd;

// Saves the frame on screen as an image, at the video's own resolution and
// without subtitles or messages ("video.saveFrame", with the file to write;
// PNG unless the name says otherwise). The engine writes a private copy
// first, which is then copied in the background to the chosen file: in a
// Flatpak that file belongs to the document portal.
class FrameCapture final : public QObject
{
    Q_OBJECT

public:
    // `scratchDirectory` holds the engine's copy for a moment.
    FrameCapture(IPlayerBackend *backend, Osd *osd, QString scratchDirectory, QObject *parent = nullptr);

    Result<void> registerInto(ActionRegistry &registry);

    // A name for the frame of `location` (or `title`, for a stream) at
    // `position` seconds: "Salt and Ember 01-02-03.png".
    static QString fileName(const QString &location, const QString &title, double position);

Q_SIGNALS:
    // The image is in place (or could not be made).
    void finished(const QString &path, bool ok);

private:
    void save(const QString &target);

    IPlayerBackend *m_backend;
    Osd *m_osd;
    QString m_scratchDirectory;
    int m_count = 0;
};

} // namespace ol
