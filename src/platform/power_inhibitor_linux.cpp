// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "power_inhibitor.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QLoggingCategory>
#include <QObject>
#include <QVariantMap>

namespace ol {

namespace {

Q_LOGGING_CATEGORY(lcPower, "ol.power")

const QString kPortalService = QStringLiteral("org.freedesktop.portal.Desktop");
const QString kPortalPath = QStringLiteral("/org/freedesktop/portal/desktop");
const QString kScreenSaverService = QStringLiteral("org.freedesktop.ScreenSaver");
const QString kScreenSaverPath = QStringLiteral("/org/freedesktop/ScreenSaver");

// The desktop portal's Inhibit (works inside Flatpak and on most desktops);
// if it is missing, the freedesktop screensaver interface. Every call is
// asynchronous: the GUI thread never waits for the bus.
class DBusPowerInhibitor final : public QObject, public IPowerInhibitor
{
public:
    explicit DBusPowerInhibitor(const QString &reason)
        : m_reason(reason)
    {
    }

    ~DBusPowerInhibitor() override
    {
        // The bus also drops what a closed connection held; this is tidy.
        release();
    }

    void setInhibition(Inhibition inhibition) override
    {
        m_wanted = inhibition;
        sync();
    }

private:
    enum class Via { None, Portal, ScreenSaver };

    void sync()
    {
        if (m_pending)
            return; // sync() runs again when the reply comes
        if (m_wanted == m_held)
            return;
        release();
        if (m_wanted != Inhibition::None)
            acquire(m_wanted);
    }

    void acquire(Inhibition inhibition)
    {
        m_pending = true;
        if (!m_portalFailed) {
            // Flags: 4 = suspend, 8 = idle (screen blanking and locking).
            const uint flags = inhibition == Inhibition::SleepAndScreen ? (4u | 8u) : 4u;
            QDBusMessage call = QDBusMessage::createMethodCall(kPortalService, kPortalPath,
                                                               QStringLiteral("org.freedesktop.portal.Inhibit"),
                                                               QStringLiteral("Inhibit"));
            call << QString() << flags << QVariantMap{{QStringLiteral("reason"), m_reason}};
            watch(call, [this, inhibition](QDBusPendingCallWatcher *w) {
                QDBusPendingReply<QDBusObjectPath> reply = *w;
                if (reply.isError()) {
                    qCInfo(lcPower).noquote() << "portal inhibit unavailable:" << reply.error().message();
                    m_portalFailed = true;
                    m_pending = false;
                    acquire(inhibition);
                    return;
                }
                held(Via::Portal, inhibition, reply.value().path(), 0);
            });
            return;
        }
        // The screensaver interface only knows about the screen; that is the
        // one thing a desktop without the portal reliably honours.
        QDBusMessage call = QDBusMessage::createMethodCall(kScreenSaverService, kScreenSaverPath,
                                                           kScreenSaverService, QStringLiteral("Inhibit"));
        call << QStringLiteral("OpenLumière") << m_reason;
        watch(call, [this, inhibition](QDBusPendingCallWatcher *w) {
            QDBusPendingReply<uint> reply = *w;
            if (reply.isError()) {
                qCWarning(lcPower).noquote() << "cannot keep the screen on:" << reply.error().message();
                m_pending = false;
                m_wanted = Inhibition::None; // give up until asked again
                return;
            }
            held(Via::ScreenSaver, inhibition, {}, reply.value());
        });
    }

    void held(Via via, Inhibition inhibition, const QString &handle, uint cookie)
    {
        m_pending = false;
        m_via = via;
        m_held = inhibition;
        m_handle = handle;
        m_cookie = cookie;
        qCInfo(lcPower) << "keeping the system awake" << (inhibition == Inhibition::SleepAndScreen ? "(screen on)" : "");
        sync(); // the wish may have changed meanwhile
    }

    void release()
    {
        if (m_via == Via::Portal) {
            QDBusConnection::sessionBus().asyncCall(QDBusMessage::createMethodCall(
                kPortalService, m_handle, QStringLiteral("org.freedesktop.portal.Request"), QStringLiteral("Close")));
        } else if (m_via == Via::ScreenSaver) {
            QDBusMessage call = QDBusMessage::createMethodCall(kScreenSaverService, kScreenSaverPath,
                                                               kScreenSaverService, QStringLiteral("UnInhibit"));
            call << m_cookie;
            QDBusConnection::sessionBus().asyncCall(call);
        }
        if (m_via != Via::None)
            qCInfo(lcPower) << "system free to sleep";
        m_via = Via::None;
        m_held = Inhibition::None;
        m_handle.clear();
        m_cookie = 0;
    }

    template<typename F>
    void watch(const QDBusMessage &call, F onReply)
    {
        auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
        connect(watcher, &QDBusPendingCallWatcher::finished, this, [watcher, onReply] {
            onReply(watcher);
            watcher->deleteLater();
        });
    }

    QString m_reason;
    Inhibition m_wanted = Inhibition::None;
    Inhibition m_held = Inhibition::None;
    Via m_via = Via::None;
    QString m_handle;
    uint m_cookie = 0;
    bool m_pending = false;
    bool m_portalFailed = false;
};

} // namespace

std::unique_ptr<IPowerInhibitor> createPowerInhibitor(const QString &reason)
{
    return std::make_unique<DBusPowerInhibitor>(reason);
}

} // namespace ol
