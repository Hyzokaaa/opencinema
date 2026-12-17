// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "shell_vm.h"

#include "action_registry.h"

#include <QCoreApplication>

namespace ol {

Result<void> ShellVm::registerInto(ActionRegistry &registry)
{
    const QList<Action> actions{
        {QStringLiteral("view.toggleFullscreen"), QStringLiteral(QT_TR_NOOP("Fullscreen")),
         [this](const QVariant &) { setFullscreen(!m_fullscreen); }, {}},
        {QStringLiteral("view.exitFullscreen"), QStringLiteral(QT_TR_NOOP("Exit fullscreen")),
         [this](const QVariant &) { setFullscreen(false); }, [this] { return m_fullscreen; }},
        // Escape: closes a prompt (the new-version one) first, then leaves
        // fullscreen, then gets out of the way (minimize).
        {QStringLiteral("view.escape"), QStringLiteral(QT_TR_NOOP("Leave fullscreen or minimize")),
         [this, &registry](const QVariant &) {
             if (registry.trigger(QStringLiteral("updates.dismiss"))) {
                 return;
             } else if (m_fullscreen) {
                 setFullscreen(false);
             } else {
                 // Out of sight, out of play: minimizing with Escape pauses.
                 registry.trigger(QStringLiteral("playback.pause"));
                 Q_EMIT minimizeRequested();
             }
         },
         {}},
        {QStringLiteral("view.toggleMaximize"), QStringLiteral(QT_TR_NOOP("Maximize")),
         [this](const QVariant &) { Q_EMIT toggleMaximizeRequested(); }, [this] { return !m_fullscreen; }},
        {QStringLiteral("view.minimize"), QStringLiteral(QT_TR_NOOP("Minimize")), [this](const QVariant &) { Q_EMIT minimizeRequested(); }, {}},
        {QStringLiteral("view.toggleStats"), QStringLiteral(QT_TR_NOOP("Statistics")),
         [this](const QVariant &) { setStatsVisible(!m_statsVisible); }, {}},
        {QStringLiteral("view.togglePlaylist"), QStringLiteral(QT_TR_NOOP("Playlist")),
         [this](const QVariant &) { togglePanel(Panel::Playlist); }, {}},
        {QStringLiteral("view.toggleSubtitlePanel"), QStringLiteral(QT_TR_NOOP("Subtitles panel")),
         [this](const QVariant &) { togglePanel(Panel::Subtitles); }, {}},
        {QStringLiteral("view.closePanel"), QStringLiteral(QT_TR_NOOP("Close panel")), [this](const QVariant &) { setPanel(Panel::None); },
         [this] { return m_panel != Panel::None; }},
        {QStringLiteral("file.openDialog"), QStringLiteral(QT_TR_NOOP("Open file…")), [this](const QVariant &) { Q_EMIT openFileRequested(); },
         {}},
        {QStringLiteral("subtitles.loadDialog"), QStringLiteral(QT_TR_NOOP("Load subtitle file…")),
         [this](const QVariant &) { Q_EMIT loadSubtitleRequested(); }, {}},
        // Asks where, then "video.saveFrame" saves it.
        {QStringLiteral("video.saveFrameDialog"), QStringLiteral(QT_TR_NOOP("Save frame as image…")),
         [this](const QVariant &) { Q_EMIT saveFrameRequested(); },
         [&registry] {
             const auto save = registry.info(QStringLiteral("video.saveFrame"));
             return save && save->enabled;
         }},
        {QStringLiteral("app.settings"), QStringLiteral(QT_TR_NOOP("Options…")), [this](const QVariant &) { Q_EMIT settingsRequested(); }, {}},
        {QStringLiteral("app.quit"), QStringLiteral(QT_TR_NOOP("Quit")), [](const QVariant &) { QCoreApplication::quit(); }, {}},
    };
    for (Action a : actions) {
        a.context = staticMetaObject.className(); // titles translate live
        if (auto r = registry.add(a); !r)
            return r;
    }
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

} // namespace ol
