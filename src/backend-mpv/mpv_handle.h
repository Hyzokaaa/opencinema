// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "result.h"

#include <QByteArray>
#include <QFuture>
#include <QList>
#include <QObject>
#include <QPair>
#include <QPromise>
#include <QString>
#include <QVariant>

#include <atomic>
#include <cstdint>
#include <memory>
#include <unordered_map>

struct mpv_handle;

namespace ol {

// Owns one mpv core. After creation every call is asynchronous: the
// synchronous client API is deliberately not exposed so nothing can block
// the GUI thread. Each request returns a future resolved by the matching
// reply event (reply_userdata → pending promise). Events are pumped on the
// thread this object lives in.
//
// Lifetime: always held through the shared_ptr returned by create(). A
// render context, if any, must be freed before the last reference drops;
// MpvVideoItem's renderer guarantees it by holding a reference.
class MpvHandle final : public QObject
{
    Q_OBJECT

public:
    using Options = QList<QPair<QByteArray, QByteArray>>;

    // Options are applied before mpv_initialize(). logLevel is what
    // mpv_request_log_messages() receives ("warn", "info", "v", "debug").
    static Result<std::shared_ptr<MpvHandle>> create(const Options &options, const QByteArray &logLevel);

    ~MpvHandle() override;

    MpvHandle(const MpvHandle &) = delete;
    MpvHandle &operator=(const MpvHandle &) = delete;

    QFuture<Result<QVariant>> command(const QList<QByteArray> &args);
    QFuture<Result<QVariant>> setProperty(const QByteArray &name, const QVariant &value);
    void observeProperty(const QByteArray &name);

    // Raw handle, only for creating the render context inside backend-mpv.
    mpv_handle *raw() const { return m_handle; }

    // Called from the render thread; each hops to this object's thread.
    void notifyRenderUpdate();
    void notifyRenderContextReady();
    void notifyRenderContextDestroyed();

Q_SIGNALS:
    void propertyChanged(const QByteArray &name, const QVariant &value);
    void fileLoaded();
    // After a seek (or a load), the new position's frame is ready.
    void playbackRestarted();
    void endFile(int reason, int error);
    void logMessage(const QString &prefix, const QString &level, const QString &text);
    void renderUpdateRequested();
    // With vo=libmpv nothing may be loaded before the render context exists.
    void renderContextReady();
    void renderContextDestroyed();
    void shutdownRequested();

private:
    using Promise = QPromise<Result<QVariant>>;

    explicit MpvHandle(mpv_handle *handle);

    static void onWakeup(void *ctx);
    void drainEvents();
    // Registers a promise; returns its reply_userdata and future.
    std::pair<uint64_t, QFuture<Result<QVariant>>> addPending();
    void resolve(uint64_t id, Result<QVariant> result);

    mpv_handle *m_handle = nullptr;
    std::atomic_bool m_drainPending{false};
    std::atomic_bool m_renderUpdatePending{false};
    uint64_t m_nextRequestId = 1; // 0 is "no reply wanted"
    std::unordered_map<uint64_t, std::shared_ptr<Promise>> m_pending;
};

} // namespace ol
