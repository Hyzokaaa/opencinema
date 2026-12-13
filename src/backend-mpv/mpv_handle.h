// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QByteArray>
#include <QList>
#include <QObject>
#include <QPair>
#include <QString>
#include <QVariant>

#include <atomic>
#include <memory>

struct mpv_handle;

namespace oc {

// Owns one mpv core. After creation every call is asynchronous: the
// synchronous client API is deliberately not exposed so nothing can block
// the GUI thread. Events are pumped on the thread this object lives in.
//
// Lifetime: always held through the shared_ptr returned by create(). The
// render context (if any) must be freed before the last reference drops,
// which MpvVideoItem's renderer guarantees by holding a reference.
class MpvHandle final : public QObject
{
    Q_OBJECT

public:
    using Options = QList<QPair<QByteArray, QByteArray>>;

    // Options are applied before mpv_initialize(). On failure returns null
    // and fills *error.
    static std::shared_ptr<MpvHandle> create(const Options &options, QString *error);

    ~MpvHandle() override;

    MpvHandle(const MpvHandle &) = delete;
    MpvHandle &operator=(const MpvHandle &) = delete;

    void commandAsync(const QList<QByteArray> &args);
    void setPropertyAsync(const QByteArray &name, const QVariant &value);
    void observeProperty(const QByteArray &name);

    // Raw handle, only for creating the render context inside backend-mpv.
    mpv_handle *raw() const { return m_handle; }

    // Called from mpv's render thread; schedules renderUpdateRequested().
    void notifyRenderUpdate();
    // Called from the render thread once the render context exists; with
    // vo=libmpv nothing may be loaded before that.
    void notifyRenderContextReady();

Q_SIGNALS:
    void propertyChanged(const QByteArray &name, const QVariant &value);
    void fileLoaded();
    void endFile(int reason, int error);
    void requestFailed(const QString &what, const QString &error);
    void renderUpdateRequested();
    void renderContextReady();
    void shutdownRequested();

private:
    explicit MpvHandle(mpv_handle *handle);

    static void onWakeup(void *ctx);
    void drainEvents();

    mpv_handle *m_handle = nullptr;
    std::atomic_bool m_drainPending{false};
    std::atomic_bool m_renderUpdatePending{false};
};

} // namespace oc
