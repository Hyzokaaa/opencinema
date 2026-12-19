// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "thumbnails_vm.h"

#include "thumbnail_service.h"

namespace ol {

ThumbnailsVm::ThumbnailsVm(ThumbnailService *service, QObject *parent)
    : QObject(parent)
    , m_service(service)
{
    connect(m_service, &ThumbnailService::ready, this, &ThumbnailsVm::show);
    connect(m_service, &ThumbnailService::availableChanged, this, [this] {
        // Another file: the last picture belongs to the previous one.
        m_image = QImage();
        Q_EMIT imageChanged();
        Q_EMIT availableChanged();
    });
}

bool ThumbnailsVm::available() const
{
    return m_service->available();
}

QString ThumbnailsVm::source() const
{
    return m_image.isNull() ? QString() : QStringLiteral("image://thumbnails/%1").arg(m_count);
}

void ThumbnailsVm::request(double seconds)
{
    m_service->request(seconds);
}

void ThumbnailsVm::show(const Thumbnail &t)
{
    // Blue, green, red, unused: QImage's RGB32 on every machine we build for
    // (little endian). Copied: the bytes belong to the thumbnail.
    m_image = QImage(reinterpret_cast<const uchar *>(t.pixels.constData()), t.width, t.height, t.stride,
                     QImage::Format_RGB32)
                  .copy();
    m_position = t.position;
    ++m_count;
    Q_EMIT imageChanged();
}

} // namespace ol
