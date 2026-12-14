// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "result.h"

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

namespace oc {

class ActionRegistry;

// Window-level UI state that is not domain state: fullscreen, overlays.
// Changed only through its actions (view.*), like everything else.
class ShellVm : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Created by the application")

    Q_PROPERTY(bool fullscreen READ fullscreen NOTIFY fullscreenChanged)
    Q_PROPERTY(bool statsVisible READ statsVisible NOTIFY statsVisibleChanged)

public:
    using QObject::QObject;

    Result<void> registerInto(ActionRegistry &registry);

    bool fullscreen() const { return m_fullscreen; }
    bool statsVisible() const { return m_statsVisible; }

    // The window manager can leave fullscreen on its own; QML reports it.
    Q_INVOKABLE void syncFullscreen(bool fullscreen);

Q_SIGNALS:
    void fullscreenChanged();
    void statsVisibleChanged();

private:
    void setFullscreen(bool fullscreen);
    void setStatsVisible(bool visible);

    bool m_fullscreen = false;
    bool m_statsVisible = false;
};

} // namespace oc
