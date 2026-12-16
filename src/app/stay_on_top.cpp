// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "stay_on_top.h"

#include <QEvent>
#include <QGuiApplication>
#include <QTimer>
#include <QWindow>

#ifdef OL_HAVE_XCB
#include <xcb/xcb.h>

#include <cstdlib>
#include <cstring>
#endif

namespace ol {

#ifdef OL_HAVE_XCB
namespace {

xcb_atom_t atom(xcb_connection_t *c, const char *name)
{
    const auto cookie = xcb_intern_atom(c, 0, uint16_t(std::strlen(name)), name);
    xcb_intern_atom_reply_t *reply = xcb_intern_atom_reply(c, cookie, nullptr);
    const xcb_atom_t a = reply ? reply->atom : XCB_ATOM_NONE;
    std::free(reply);
    return a;
}

// EWMH: a _NET_WM_STATE client message to the root window, which the window
// manager answers by adding or removing _NET_WM_STATE_ABOVE.
bool askWindowManager(QWindow *window, bool on)
{
    auto *x11 = qGuiApp->nativeInterface<QNativeInterface::QX11Application>();
    if (!x11 || !window->isVisible())
        return false;
    xcb_connection_t *c = x11->connection();
    xcb_client_message_event_t ev{};
    ev.response_type = XCB_CLIENT_MESSAGE;
    ev.format = 32;
    ev.window = xcb_window_t(window->winId());
    ev.type = atom(c, "_NET_WM_STATE");
    ev.data.data32[0] = on ? 1 : 0; // _NET_WM_STATE_ADD / _REMOVE
    ev.data.data32[1] = atom(c, "_NET_WM_STATE_ABOVE");
    ev.data.data32[2] = 0;
    ev.data.data32[3] = 1; // source: a normal application
    const xcb_window_t root = xcb_setup_roots_iterator(xcb_get_setup(c)).data->root;
    xcb_send_event(c, 0, root, XCB_EVENT_MASK_SUBSTRUCTURE_REDIRECT | XCB_EVENT_MASK_SUBSTRUCTURE_NOTIFY,
                   reinterpret_cast<const char *>(&ev));
    xcb_flush(c);
    return true;
}

} // namespace
#endif

StayOnTopWatcher::StayOnTopWatcher(QWindow *window)
    : QObject(window)
    , m_window(window)
{
    connect(window, SIGNAL(onTopChanged()), this, SLOT(apply()));
    connect(window, &QWindow::visibleChanged, this, [this](bool visible) {
        m_settle = visible;
        apply();
    });
    connect(window, &QWindow::windowStateChanged, this, [this](Qt::WindowState state) {
        if (state == Qt::WindowMinimized)
            m_settle = true; // restored later: placed again
    });
    window->installEventFilter(this);
    apply();
}

void StayOnTopWatcher::apply()
{
    if (m_window)
        setStayOnTop(m_window, m_window->property("onTop").toBool());
}

bool StayOnTopWatcher::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_window && event->type() == QEvent::Expose && m_settle && m_window->isExposed()) {
        m_settle = false;
        // After this expose the window manager is done placing the window.
        QTimer::singleShot(150, this, [this] {
            if (m_window && m_window->property("onTop").toBool())
                reassertStayOnTop(m_window);
        });
    }
    return QObject::eventFilter(watched, event);
}

void reassertStayOnTop(QWindow *window)
{
#ifdef OL_HAVE_XCB
    if (askWindowManager(window, false) && askWindowManager(window, true))
        return;
#endif
    setStayOnTop(window, true);
}

void setStayOnTop(QWindow *window, bool on)
{
    if (!window)
        return;
#ifdef OL_HAVE_XCB
    if (askWindowManager(window, on)) {
        // Keep Qt's view in step without remapping the window.
        window->setProperty("_oc_onTop", on);
        return;
    }
#endif
    window->setFlag(Qt::WindowStaysOnTopHint, on);
}

} // namespace ol
