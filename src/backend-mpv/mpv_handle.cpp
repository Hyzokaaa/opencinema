// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "mpv_handle.h"

#include <QThread>
#include <QVariantList>
#include <QVariantMap>

#include <mpv/client.h>

#include <vector>

namespace ol {

namespace {

QVariant nodeToVariant(const mpv_node &node)
{
    switch (node.format) {
    case MPV_FORMAT_STRING:
        return QString::fromUtf8(node.u.string);
    case MPV_FORMAT_FLAG:
        return node.u.flag != 0;
    case MPV_FORMAT_INT64:
        return static_cast<qlonglong>(node.u.int64);
    case MPV_FORMAT_DOUBLE:
        return node.u.double_;
    case MPV_FORMAT_BYTE_ARRAY:
        return QByteArray(static_cast<const char *>(node.u.ba->data), qsizetype(node.u.ba->size));
    case MPV_FORMAT_NODE_ARRAY: {
        QVariantList list;
        for (int i = 0; i < node.u.list->num; ++i)
            list.append(nodeToVariant(node.u.list->values[i]));
        return list;
    }
    case MPV_FORMAT_NODE_MAP: {
        QVariantMap map;
        for (int i = 0; i < node.u.list->num; ++i)
            map.insert(QString::fromUtf8(node.u.list->keys[i]), nodeToVariant(node.u.list->values[i]));
        return map;
    }
    default:
        return {};
    }
}

Error engineError(int rc)
{
    return Error{Error::Code::Engine, QString::fromUtf8(mpv_error_string(rc))};
}

} // namespace

Result<std::shared_ptr<MpvHandle>> MpvHandle::create(const Options &options, const QByteArray &logLevel)
{
    mpv_handle *raw = mpv_create();
    if (!raw)
        return fail(Error::Code::Engine, QStringLiteral("mpv_create failed (is LC_NUMERIC set to \"C\"?)"));

    // Pre-initialization configuration is the only place where the
    // synchronous API is acceptable: the core is not running yet.
    for (const auto &[name, value] : options) {
        const int rc = mpv_set_option_string(raw, name.constData(), value.constData());
        if (rc < 0) {
            mpv_terminate_destroy(raw);
            return fail(Error::Code::InvalidArgument,
                        QStringLiteral("option %1=%2: %3")
                            .arg(QString::fromUtf8(name), QString::fromUtf8(value),
                                 QString::fromUtf8(mpv_error_string(rc))));
        }
    }

    int rc = mpv_initialize(raw);
    if (rc < 0) {
        mpv_terminate_destroy(raw);
        return fail(Error::Code::Engine, QStringLiteral("mpv_initialize: %1").arg(QString::fromUtf8(mpv_error_string(rc))));
    }
    rc = mpv_request_log_messages(raw, logLevel.constData());
    if (rc < 0) {
        mpv_terminate_destroy(raw);
        return fail(Error::Code::InvalidArgument,
                    QStringLiteral("log level %1: %2").arg(QString::fromUtf8(logLevel), QString::fromUtf8(mpv_error_string(rc))));
    }

    // The last reference may be dropped on the render thread; the QObject
    // must still die on its own thread.
    auto deleter = [](MpvHandle *h) {
        if (QThread::currentThread() == h->thread())
            delete h;
        else
            h->deleteLater();
    };
    return std::shared_ptr<MpvHandle>(new MpvHandle(raw), deleter);
}

MpvHandle::MpvHandle(mpv_handle *handle)
    : m_handle(handle)
{
    mpv_set_wakeup_callback(m_handle, &MpvHandle::onWakeup, this);
}

MpvHandle::~MpvHandle()
{
    mpv_set_wakeup_callback(m_handle, nullptr, nullptr);
    mpv_terminate_destroy(m_handle);
    for (auto &[id, promise] : m_pending) {
        promise->addResult(fail(Error::Code::Cancelled, QStringLiteral("mpv core destroyed")));
        promise->finish();
    }
}

std::pair<uint64_t, QFuture<Result<QVariant>>> MpvHandle::addPending()
{
    const uint64_t id = m_nextRequestId++;
    auto promise = std::make_shared<Promise>();
    promise->start();
    QFuture<Result<QVariant>> future = promise->future();
    m_pending.emplace(id, std::move(promise));
    return {id, future};
}

void MpvHandle::resolve(uint64_t id, Result<QVariant> result)
{
    const auto it = m_pending.find(id);
    if (it == m_pending.end())
        return;
    it->second->addResult(std::move(result));
    it->second->finish();
    m_pending.erase(it);
}

QFuture<Result<QVariant>> MpvHandle::command(const QList<QByteArray> &args)
{
    std::vector<const char *> argv;
    argv.reserve(args.size() + 1);
    for (const auto &a : args)
        argv.push_back(a.constData());
    argv.push_back(nullptr);

    auto [id, future] = addPending();
    const int rc = mpv_command_async(m_handle, id, argv.data());
    if (rc < 0)
        resolve(id, std::unexpected(engineError(rc)));
    return future;
}

QFuture<Result<QVariant>> MpvHandle::setProperty(const QByteArray &name, const QVariant &value)
{
    auto [id, future] = addPending();
    const char *n = name.constData();
    int rc = 0;
    switch (value.typeId()) {
    case QMetaType::Bool: {
        int flag = value.toBool() ? 1 : 0;
        rc = mpv_set_property_async(m_handle, id, n, MPV_FORMAT_FLAG, &flag);
        break;
    }
    case QMetaType::Int:
    case QMetaType::LongLong: {
        int64_t v = value.toLongLong();
        rc = mpv_set_property_async(m_handle, id, n, MPV_FORMAT_INT64, &v);
        break;
    }
    case QMetaType::Double: {
        double v = value.toDouble();
        rc = mpv_set_property_async(m_handle, id, n, MPV_FORMAT_DOUBLE, &v);
        break;
    }
    default: {
        const QByteArray s = value.toString().toUtf8();
        const char *str = s.constData();
        rc = mpv_set_property_async(m_handle, id, n, MPV_FORMAT_STRING, &str);
        break;
    }
    }
    if (rc < 0)
        resolve(id, std::unexpected(engineError(rc)));
    return future;
}

void MpvHandle::observeProperty(const QByteArray &name)
{
    mpv_observe_property(m_handle, 0, name.constData(), MPV_FORMAT_NODE);
}

void MpvHandle::notifyRenderUpdate()
{
    if (m_renderUpdatePending.exchange(true))
        return;
    QMetaObject::invokeMethod(this, [this] {
        m_renderUpdatePending = false;
        Q_EMIT renderUpdateRequested();
    }, Qt::QueuedConnection);
}

void MpvHandle::notifyRenderContextReady()
{
    QMetaObject::invokeMethod(this, &MpvHandle::renderContextReady, Qt::QueuedConnection);
}

void MpvHandle::notifyRenderContextDestroyed()
{
    QMetaObject::invokeMethod(this, &MpvHandle::renderContextDestroyed, Qt::QueuedConnection);
}

void MpvHandle::onWakeup(void *ctx)
{
    // Runs on an mpv thread: only hop to our thread, coalescing wakeups.
    auto *self = static_cast<MpvHandle *>(ctx);
    if (self->m_drainPending.exchange(true))
        return;
    QMetaObject::invokeMethod(self, &MpvHandle::drainEvents, Qt::QueuedConnection);
}

void MpvHandle::drainEvents()
{
    m_drainPending = false;
    for (;;) {
        // Timeout 0: never blocks.
        mpv_event *ev = mpv_wait_event(m_handle, 0);
        switch (ev->event_id) {
        case MPV_EVENT_NONE:
            return;
        case MPV_EVENT_PROPERTY_CHANGE: {
            const auto *prop = static_cast<mpv_event_property *>(ev->data);
            QVariant value;
            if (prop->format == MPV_FORMAT_NODE)
                value = nodeToVariant(*static_cast<mpv_node *>(prop->data));
            Q_EMIT propertyChanged(QByteArray(prop->name), value);
            break;
        }
        case MPV_EVENT_COMMAND_REPLY: {
            if (ev->error < 0) {
                resolve(ev->reply_userdata, std::unexpected(engineError(ev->error)));
            } else {
                const auto *cmd = static_cast<mpv_event_command *>(ev->data);
                resolve(ev->reply_userdata, nodeToVariant(cmd->result));
            }
            break;
        }
        case MPV_EVENT_SET_PROPERTY_REPLY:
            if (ev->error < 0)
                resolve(ev->reply_userdata, std::unexpected(engineError(ev->error)));
            else
                resolve(ev->reply_userdata, QVariant());
            break;
        case MPV_EVENT_LOG_MESSAGE: {
            const auto *msg = static_cast<mpv_event_log_message *>(ev->data);
            Q_EMIT logMessage(QString::fromUtf8(msg->prefix), QString::fromUtf8(msg->level),
                              QString::fromUtf8(msg->text).trimmed());
            break;
        }
        case MPV_EVENT_FILE_LOADED:
            Q_EMIT fileLoaded();
            break;
        case MPV_EVENT_PLAYBACK_RESTART:
            Q_EMIT playbackRestarted();
            break;
        case MPV_EVENT_END_FILE: {
            const auto *ef = static_cast<mpv_event_end_file *>(ev->data);
            Q_EMIT endFile(ef->reason, ef->error);
            break;
        }
        case MPV_EVENT_SHUTDOWN:
            Q_EMIT shutdownRequested();
            return;
        default:
            break;
        }
    }
}

} // namespace ol
