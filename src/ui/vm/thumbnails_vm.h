// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QImage>
#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

namespace ol {

class ThumbnailService;
struct Thumbnail;

// The progress bar's previews: QML asks for a moment and shows the picture
// at `source` (an image provider the app registers reads image()).
class ThumbnailsVm : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Created by the application")

    Q_PROPERTY(bool available READ available NOTIFY availableChanged)
    Q_PROPERTY(QString source READ source NOTIFY imageChanged)
    Q_PROPERTY(double position READ position NOTIFY imageChanged) // seconds of the picture
    Q_PROPERTY(int width READ width NOTIFY imageChanged)
    Q_PROPERTY(int height READ height NOTIFY imageChanged)

public:
    explicit ThumbnailsVm(ThumbnailService *service, QObject *parent = nullptr);

    bool available() const;
    QString source() const;
    double position() const { return m_position; }
    int width() const { return m_image.width(); }
    int height() const { return m_image.height(); }
    QImage image() const { return m_image; }

    Q_INVOKABLE void request(double seconds);

Q_SIGNALS:
    void availableChanged();
    void imageChanged();

private:
    void show(const Thumbnail &thumbnail);

    ThumbnailService *m_service;
    QImage m_image;
    double m_position = 0;
    int m_count = 0; // in the URL: a new picture is a new image to QML
};

} // namespace ol
