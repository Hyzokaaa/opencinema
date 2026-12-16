// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>

namespace ol {

class ActionRegistry;
class HistoryStore;
class SettingsStore;

// Starting without a file brings back the last video, paused; ResumeService
// then puts it where it was left. Off with the "playback.reopenLast" setting.
class LastSession final : public QObject
{
    Q_OBJECT

public:
    LastSession(HistoryStore *history, SettingsStore *settings, ActionRegistry *actions, QObject *parent = nullptr);

    void restore();
    // "Continue watching" (taskbar, --continue): the last video, playing,
    // whatever the setting says.
    void resume();

Q_SIGNALS:
    // Done deciding (opened something or not); for tests.
    void finished(bool opened);

private:
    void openLast(bool paused);

    HistoryStore *m_history;
    SettingsStore *m_settings;
    ActionRegistry *m_actions;
};

} // namespace ol
