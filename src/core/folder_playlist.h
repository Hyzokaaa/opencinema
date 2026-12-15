// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "result.h"

#include <QObject>
#include <QStringList>
#include <QThreadPool>

namespace ol {

class ActionRegistry;
class IPlayerBackend;

// The basic playlist of phase 1: the video files in the folder of what is
// playing, in natural order ("Ep 2" before "Ep 10"). Previous/next and
// auto-advance at the end of a file go through "file.open", like any open.
class FolderPlaylist final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QStringList items READ items NOTIFY itemsChanged)
    Q_PROPERTY(int currentIndex READ currentIndex NOTIFY currentIndexChanged)

public:
    FolderPlaylist(IPlayerBackend *backend, ActionRegistry *actions, QObject *parent = nullptr);
    ~FolderPlaylist() override;

    Result<void> registerInto(ActionRegistry &registry);

    // Absolute paths, sorted.
    QStringList items() const { return m_items; }
    // -1 when the current file is not in the list (or nothing plays).
    int currentIndex() const { return m_currentIndex; }

    // Sorting and filtering rules, exposed for tests.
    static bool isVideoFile(const QString &fileName);
    static void naturalSort(QStringList &paths);
    // <0, 0, >0 like strcmp; numbers compare by value, letters ignore case.
    static int naturalCompare(QStringView a, QStringView b);
    // The real path behind a Flatpak document portal path, if the sandbox
    // can read it; empty otherwise. Touches the disk: call off the GUI thread.
    static QString portalHostPath(const QString &location);

Q_SIGNALS:
    void itemsChanged();
    void currentIndexChanged();

private:
    void onLocationChanged();
    void play(int index);
    void setItems(const QStringList &items);
    void updateCurrentIndex();

    IPlayerBackend *m_backend;
    ActionRegistry *m_actions;
    QStringList m_items;
    QString m_folder;
    // The playing file came through the document portal: its real path.
    QString m_portalLocation;
    QString m_hostLocation;
    int m_currentIndex = -1;
    quint64 m_generation = 0;
    QThreadPool m_scanner;
};

} // namespace ol
