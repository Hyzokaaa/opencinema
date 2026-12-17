// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "result.h"

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

namespace ol {

class ActionRegistry;

// Window-level UI state that is not domain state: fullscreen, overlays,
// side panel, dialogs. Changed only through its actions (view.*, file.*),
// like everything else.
class ShellVm : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Created by the application")

    Q_PROPERTY(bool fullscreen READ fullscreen NOTIFY fullscreenChanged)
    Q_PROPERTY(bool statsVisible READ statsVisible NOTIFY statsVisibleChanged)
    // Side panel page: None, Playlist or Subtitles.
    Q_PROPERTY(Panel panel READ panel NOTIFY panelChanged)

public:
    enum class Panel { None, Playlist, Subtitles };
    Q_ENUM(Panel)

    using QObject::QObject;

    Result<void> registerInto(ActionRegistry &registry);

    bool fullscreen() const { return m_fullscreen; }
    bool statsVisible() const { return m_statsVisible; }
    Panel panel() const { return m_panel; }

    // The window manager can leave fullscreen on its own; QML reports it.
    Q_INVOKABLE void syncFullscreen(bool fullscreen);

Q_SIGNALS:
    void fullscreenChanged();
    void statsVisibleChanged();
    void panelChanged();
    // QML owns the dialogs; these ask it to show one.
    void openFileRequested();
    void loadSubtitleRequested();
    void saveFrameRequested();
    void settingsRequested();
    void minimizeRequested();
    void toggleMaximizeRequested();

private:
    void setFullscreen(bool fullscreen);
    void setStatsVisible(bool visible);
    void setPanel(Panel panel);
    void togglePanel(Panel panel);

    bool m_fullscreen = false;
    bool m_statsVisible = false;
    Panel m_panel = Panel::None;
};

} // namespace ol
