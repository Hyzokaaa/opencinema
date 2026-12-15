// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QtQmlIntegration/qqmlintegration.h>

namespace ol {

class FolderPlaylist;

// The folder playlist for the side panel. Playing an entry is the
// "playlist.play" action with its index.
class PlaylistVm : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Created by the application")

    // [{name, path, current}] in play order.
    Q_PROPERTY(QVariantList items READ items NOTIFY itemsChanged)
    Q_PROPERTY(int currentIndex READ currentIndex NOTIFY itemsChanged)
    Q_PROPERTY(int count READ count NOTIFY itemsChanged)
    // Name of the folder, for the panel header.
    Q_PROPERTY(QString folderName READ folderName NOTIFY itemsChanged)

public:
    explicit PlaylistVm(FolderPlaylist *playlist, QObject *parent = nullptr);

    QVariantList items() const;
    int currentIndex() const;
    int count() const;
    QString folderName() const;

Q_SIGNALS:
    void itemsChanged();

private:
    FolderPlaylist *m_playlist;
};

} // namespace ol
