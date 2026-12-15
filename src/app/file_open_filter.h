// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QUrl>

#include <functional>

namespace ol {

// macOS hands files opened from Finder ("Open with", double click, drop on
// the Dock icon) to the application as QFileOpenEvent, not as arguments.
// Files that arrive before the player is ready are kept until setHandler().
class FileOpenFilter final : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;

    void setHandler(std::function<void(const QUrl &)> handler);
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    std::function<void(const QUrl &)> m_handler;
    QUrl m_pending;
};

} // namespace ol
