// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QString>

namespace ol {

// Channel for short on-screen messages ("Volume 80%"). Core decides what
// to say; the UI decides how and for how long to show it.
class Osd final : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;

    void show(const QString &text) { Q_EMIT message(text); }

Q_SIGNALS:
    void message(const QString &text);
};

} // namespace ol
