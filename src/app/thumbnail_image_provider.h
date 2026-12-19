// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "thumbnails_vm.h"

#include <QPointer>
#include <QQuickImageProvider>

namespace ol {

// "image://thumbnails/<n>": the latest progress bar preview.
class ThumbnailImageProvider final : public QQuickImageProvider
{
public:
    explicit ThumbnailImageProvider(ThumbnailsVm *thumbnails)
        : QQuickImageProvider(QQuickImageProvider::Image)
        , m_thumbnails(thumbnails)
    {
    }

    QImage requestImage(const QString &, QSize *size, const QSize &) override
    {
        const QImage image = m_thumbnails ? m_thumbnails->image() : QImage();
        if (size)
            *size = image.size();
        return image;
    }

private:
    QPointer<ThumbnailsVm> m_thumbnails;
};

} // namespace ol
