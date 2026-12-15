// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QPointer>
#include <QWindow>

namespace ol {

// Keeps a window above the others, or stops, right away. X11 applies the
// Qt flag only when a window is mapped, so there the window manager is
// asked with _NET_WM_STATE; elsewhere the flag is enough. Wayland gives
// applications no way to do this: nothing happens there.
void setStayOnTop(QWindow *window, bool on);

// Follows the window's QML "onTop" property and applies it.
class StayOnTopWatcher final : public QObject
{
    Q_OBJECT

public:
    explicit StayOnTopWatcher(QWindow *window);

public Q_SLOTS:
    void apply();

private:
    QPointer<QWindow> m_window;
};

} // namespace ol
