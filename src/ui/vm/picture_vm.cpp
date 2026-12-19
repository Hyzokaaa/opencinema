// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "picture_vm.h"

#include "picture_controls.h"

#include <QVariantMap>

namespace ol {

PictureVm::PictureVm(PictureControls *controls, QObject *parent)
    : QObject(parent)
    , m_controls(controls)
{
    connect(m_controls, &PictureControls::changed, this, &PictureVm::changed);
}

QString PictureVm::aspect() const
{
    return m_controls->picture().aspect;
}

QVariantList PictureVm::aspects() const
{
    QVariantList out;
    for (const QString &a : PictureControls::aspects())
        out.append(QVariantMap{{QStringLiteral("value"), a},
                               {QStringLiteral("title"), a.isEmpty() ? tr("The video's own") : a}});
    return out;
}

int PictureVm::zoomPercent() const
{
    return qRound(100 + m_controls->picture().zoom * 10);
}

bool PictureVm::fill() const
{
    return m_controls->picture().fill;
}

int PictureVm::rotation() const
{
    return m_controls->picture().rotation;
}

int PictureVm::brightness() const
{
    return m_controls->picture().brightness;
}

int PictureVm::contrast() const
{
    return m_controls->picture().contrast;
}

int PictureVm::saturation() const
{
    return m_controls->picture().saturation;
}

} // namespace ol
