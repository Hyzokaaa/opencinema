// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QPointer>
#include <QQuickFramebufferObject>
#include <QtQmlIntegration/qqmlintegration.h>

#include <memory>

namespace oc {

class MpvBackend;
class MpvHandle;

// QML "VideoSurface": draws an MpvBackend through the libmpv OpenGL render
// API. QML only hands it the opaque backend object (PlayerVm.engine); it
// never calls the backend. Requires the scene graph to run on OpenGL.
class MpvVideoItem : public QQuickFramebufferObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(VideoSurface)

    Q_PROPERTY(QObject *backend READ backend WRITE setBackend NOTIFY backendChanged)

public:
    explicit MpvVideoItem(QQuickItem *parent = nullptr);
    ~MpvVideoItem() override;

    Renderer *createRenderer() const override;

    QObject *backend() const;
    void setBackend(QObject *backend);

    // Read by the renderer in synchronize() (GUI thread blocked).
    std::shared_ptr<MpvHandle> handle() const { return m_handle; }

Q_SIGNALS:
    void backendChanged();

private:
    QPointer<MpvBackend> m_backend;
    std::shared_ptr<MpvHandle> m_handle;
};

} // namespace oc
