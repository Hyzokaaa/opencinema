// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "file_open_filter.h"

#include <QFileOpenEvent>

namespace ol {

void FileOpenFilter::setHandler(std::function<void(const QUrl &)> handler)
{
    m_handler = std::move(handler);
    if (m_handler && m_pending.isValid())
        m_handler(std::exchange(m_pending, {}));
}

bool FileOpenFilter::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() != QEvent::FileOpen)
        return QObject::eventFilter(watched, event);
    const QUrl url = static_cast<QFileOpenEvent *>(event)->url();
    if (m_handler)
        m_handler(url);
    else
        m_pending = url; // the last one wins, like the command line
    return true;
}

} // namespace ol
