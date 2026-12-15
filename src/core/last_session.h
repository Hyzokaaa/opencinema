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

Q_SIGNALS:
    // Done deciding (opened something or not); for tests.
    void finished(bool opened);

private:
    HistoryStore *m_history;
    SettingsStore *m_settings;
    ActionRegistry *m_actions;
};

} // namespace ol
