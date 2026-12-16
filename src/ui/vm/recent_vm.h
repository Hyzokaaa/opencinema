// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QVariantList>
#include <QtQmlIntegration/qqmlintegration.h>

namespace ol {

class RecentFiles;

// "Open recent": each entry is {title, location, position, duration}, the
// title already falling back to the file name.
class RecentVm : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Created by the application")

    Q_PROPERTY(QVariantList items READ items NOTIFY changed)

public:
    explicit RecentVm(const RecentFiles *recent, QObject *parent = nullptr);

    QVariantList items() const;

Q_SIGNALS:
    void changed();

private:
    const RecentFiles *m_recent;
};

} // namespace ol
