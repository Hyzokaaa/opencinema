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

// Asks again even if the window manager already lists the window as on
// top: one asked while the window was still being mapped can keep the mark
// without being raised to that layer (GNOME on X11).
void reassertStayOnTop(QWindow *window);

// Follows the window's QML "onTop" property and applies it. Each time the
// window comes on screen (opened, restored) it is asked once more, once the
// window manager has placed it.
class StayOnTopWatcher final : public QObject
{
    Q_OBJECT

public:
    explicit StayOnTopWatcher(QWindow *window);

public Q_SLOTS:
    void apply();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    QPointer<QWindow> m_window;
    bool m_settle = true; // ask again at the next expose
};

} // namespace ol
