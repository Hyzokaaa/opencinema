// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "shell_vm.h"

#include "action_registry.h"

#include <QCoreApplication>

namespace oc {

Result<void> ShellVm::registerInto(ActionRegistry &registry)
{
    const QList<Action> actions{
        {QStringLiteral("view.toggleFullscreen"), tr("Fullscreen"),
         [this](const QVariant &) { setFullscreen(!m_fullscreen); }, {}},
        {QStringLiteral("view.exitFullscreen"), tr("Exit fullscreen"),
         [this](const QVariant &) { setFullscreen(false); }, [this] { return m_fullscreen; }},
        {QStringLiteral("view.toggleStats"), tr("Statistics"),
         [this](const QVariant &) { setStatsVisible(!m_statsVisible); }, {}},
        {QStringLiteral("view.togglePlaylist"), tr("Playlist"),
         [this](const QVariant &) { togglePanel(Panel::Playlist); }, {}},
        {QStringLiteral("view.toggleSubtitlePanel"), tr("Subtitles panel"),
         [this](const QVariant &) { togglePanel(Panel::Subtitles); }, {}},
        {QStringLiteral("view.closePanel"), tr("Close panel"), [this](const QVariant &) { setPanel(Panel::None); },
         [this] { return m_panel != Panel::None; }},
        {QStringLiteral("file.openDialog"), tr("Open file…"), [this](const QVariant &) { Q_EMIT openFileRequested(); },
         {}},
        {QStringLiteral("subtitles.loadDialog"), tr("Load subtitle file…"),
         [this](const QVariant &) { Q_EMIT loadSubtitleRequested(); }, {}},
        {QStringLiteral("app.quit"), tr("Quit"), [](const QVariant &) { QCoreApplication::quit(); }, {}},
    };
    for (const Action &a : actions)
        if (auto r = registry.add(a); !r)
            return r;
    return {};
}

void ShellVm::syncFullscreen(bool fullscreen)
{
    setFullscreen(fullscreen);
}

void ShellVm::setFullscreen(bool fullscreen)
{
    if (m_fullscreen == fullscreen)
        return;
    m_fullscreen = fullscreen;
    Q_EMIT fullscreenChanged();
}

void ShellVm::setPanel(Panel panel)
{
    if (m_panel == panel)
        return;
    m_panel = panel;
    Q_EMIT panelChanged();
}

void ShellVm::togglePanel(Panel panel)
{
    setPanel(m_panel == panel ? Panel::None : panel);
}

void ShellVm::setStatsVisible(bool visible)
{
    if (m_statsVisible == visible)
        return;
    m_statsVisible = visible;
    Q_EMIT statsVisibleChanged();
}

} // namespace oc
