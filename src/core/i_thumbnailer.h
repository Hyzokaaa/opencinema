// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QByteArray>
#include <QObject>
#include <QString>

namespace ol {

// A small picture of one moment of a video, for the progress bar.
struct Thumbnail
{
    double position = 0; // seconds it was asked for
    int width = 0;
    int height = 0;
    int stride = 0;      // bytes per row
    QByteArray pixels;   // 4 bytes a pixel: blue, green, red, unused
};

// Makes thumbnails of a file, on its own (another decoder than the one
// playing). Requests are coalesced: while one is being made, only the
// latest new one is kept. Implemented over libmpv in backend-mpv and by a
// fake in tests.
class IThumbnailer : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;
    ~IThumbnailer() override = default;

    // The file to take pictures of; empty: none.
    virtual void setSource(const QString &location) = 0;
    virtual void request(double seconds) = 0;

Q_SIGNALS:
    void ready(const ol::Thumbnail &thumbnail);
};

} // namespace ol
