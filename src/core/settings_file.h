// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QString>
#include <QThreadPool>
#include <QTimer>

namespace ol {

class SettingsStore;

// Keeps a SettingsStore in sync with settings.json. Loads once at start-up;
// afterwards every change is written shortly after, on a worker thread,
// atomically (QSaveFile), so the GUI thread never touches the disk.
class SettingsFile final : public QObject
{
    Q_OBJECT

public:
    static constexpr int kSaveDelayMs = 500;

    SettingsFile(SettingsStore *store, QString path, QObject *parent = nullptr);
    // Writes pending changes and waits for the writer.
    ~SettingsFile() override;

    // Blocking read, meant for start-up before the window exists. A missing
    // file is fine (defaults); problems are logged, never fatal.
    void load();
    void flush();
    const QString &path() const { return m_path; }
    // True after a load that could not be understood: never overwritten.
    bool isReadOnly() const { return m_readOnly; }

private:
    void scheduleSave();

    SettingsStore *m_store;
    QString m_path;
    QTimer m_saveTimer;
    QThreadPool m_writer; // one thread: writes stay in order
    bool m_readOnly = false;
};

} // namespace ol
