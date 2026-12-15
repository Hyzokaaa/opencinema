// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "osd_vm.h"

#include "osd.h"

namespace ol {

OsdVm::OsdVm(Osd *osd, int timeoutMs, QObject *parent)
    : QObject(parent)
{
    m_hideTimer.setSingleShot(true);
    m_hideTimer.setInterval(timeoutMs);
    connect(&m_hideTimer, &QTimer::timeout, this, [this] { setVisible(false); });
    connect(osd, &Osd::message, this, &OsdVm::show);
}

void OsdVm::show(const QString &text)
{
    if (m_text != text) {
        m_text = text;
        Q_EMIT textChanged();
    }
    setVisible(true);
    m_hideTimer.start();
}

void OsdVm::setVisible(bool visible)
{
    if (m_visible == visible)
        return;
    m_visible = visible;
    Q_EMIT visibleChanged();
}

} // namespace ol
