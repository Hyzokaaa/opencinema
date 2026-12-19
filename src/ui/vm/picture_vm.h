// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QVariantList>
#include <QtQmlIntegration/qqmlintegration.h>

namespace ol {

class PictureControls;

// The Video submenu's marks and values; changes go through "video.*".
class PictureVm : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Created by the application")

    Q_PROPERTY(QString aspect READ aspect NOTIFY changed)
    // [{value, title}] for the aspect ratio choices.
    Q_PROPERTY(QVariantList aspects READ aspects CONSTANT)
    Q_PROPERTY(int zoomPercent READ zoomPercent NOTIFY changed)
    Q_PROPERTY(bool fill READ fill NOTIFY changed)
    Q_PROPERTY(int rotation READ rotation NOTIFY changed)
    Q_PROPERTY(int brightness READ brightness NOTIFY changed)
    Q_PROPERTY(int contrast READ contrast NOTIFY changed)
    Q_PROPERTY(int saturation READ saturation NOTIFY changed)

public:
    explicit PictureVm(PictureControls *controls, QObject *parent = nullptr);

    QString aspect() const;
    QVariantList aspects() const;
    int zoomPercent() const;
    bool fill() const;
    int rotation() const;
    int brightness() const;
    int contrast() const;
    int saturation() const;

Q_SIGNALS:
    void changed();

private:
    PictureControls *m_controls;
};

} // namespace ol
