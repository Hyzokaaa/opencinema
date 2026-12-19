// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "i_thumbnailer.h"

#include <QList>

namespace ol {

// Remembers what it was asked; pictures come when the test says so.
class FakeThumbnailer final : public IThumbnailer
{
    Q_OBJECT

public:
    using IThumbnailer::IThumbnailer;

    void setSource(const QString &location) override { sources << location; }
    void request(double seconds) override { requests << seconds; }

    void deliver(double seconds)
    {
        Q_EMIT ready(Thumbnail{seconds, 2, 1, 8, QByteArray(8, '\x7f')});
    }

    QStringList sources;
    QList<double> requests;
};

} // namespace ol
