// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "playlist_vm.h"

#include "folder_playlist.h"

#include <QDir>
#include <QFileInfo>

namespace ol {

PlaylistVm::PlaylistVm(FolderPlaylist *playlist, QObject *parent)
    : QObject(parent)
    , m_playlist(playlist)
{
    connect(playlist, &FolderPlaylist::itemsChanged, this, &PlaylistVm::itemsChanged);
    connect(playlist, &FolderPlaylist::currentIndexChanged, this, &PlaylistVm::itemsChanged);
}

QVariantList PlaylistVm::items() const
{
    QVariantList out;
    const QStringList paths = m_playlist->items();
    for (qsizetype i = 0; i < paths.size(); ++i) {
        const QFileInfo fi(paths.at(i));
        out.append(QVariantMap{
            {QStringLiteral("name"), fi.completeBaseName()},
            {QStringLiteral("path"), paths.at(i)},
            {QStringLiteral("current"), i == m_playlist->currentIndex()},
        });
    }
    return out;
}

int PlaylistVm::currentIndex() const
{
    return m_playlist->currentIndex();
}

int PlaylistVm::count() const
{
    return int(m_playlist->items().size());
}

QString PlaylistVm::folderName() const
{
    const QStringList paths = m_playlist->items();
    return paths.isEmpty() ? QString() : QFileInfo(paths.first()).absoluteDir().dirName();
}

} // namespace ol
