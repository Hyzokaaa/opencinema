// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "folder_playlist.h"

#include "action_registry.h"
#include "i_player_backend.h"
#include "player_state.h"

#include <QCollator>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QMetaObject>

#include <algorithm>

namespace oc {

namespace {

QString tr(const char *text)
{
    return QCoreApplication::translate("FolderPlaylist", text);
}

const QStringList kVideoSuffixes{
    QStringLiteral("mkv"), QStringLiteral("mp4"),  QStringLiteral("m4v"), QStringLiteral("webm"),
    QStringLiteral("avi"), QStringLiteral("mov"),  QStringLiteral("wmv"), QStringLiteral("ts"),
    QStringLiteral("m2ts"), QStringLiteral("mpg"), QStringLiteral("mpeg"), QStringLiteral("flv"),
    QStringLiteral("ogv"), QStringLiteral("3gp"),
};

QStringList scanFolder(const QString &folder)
{
    QStringList out;
    const QFileInfoList entries = QDir(folder).entryInfoList(QDir::Files | QDir::Readable);
    for (const QFileInfo &fi : entries)
        if (FolderPlaylist::isVideoFile(fi.fileName()))
            out.append(fi.absoluteFilePath());
    FolderPlaylist::naturalSort(out);
    return out;
}

} // namespace

FolderPlaylist::FolderPlaylist(IPlayerBackend *backend, ActionRegistry *actions, QObject *parent)
    : QObject(parent)
    , m_backend(backend)
    , m_actions(actions)
{
    m_scanner.setMaxThreadCount(1);
    connect(backend->state(), &PlayerState::mediaLocationChanged, this, &FolderPlaylist::onLocationChanged);
    connect(backend, &IPlayerBackend::endOfFile, this, [this] {
        if (m_currentIndex >= 0 && m_currentIndex + 1 < m_items.size())
            play(m_currentIndex + 1);
    });
}

FolderPlaylist::~FolderPlaylist()
{
    m_scanner.waitForDone();
}

Result<void> FolderPlaylist::registerInto(ActionRegistry &registry)
{
    const QList<Action> actions{
        {QStringLiteral("playlist.next"), tr("Next file"), [this](const QVariant &) { play(m_currentIndex + 1); },
         [this] { return m_currentIndex >= 0 && m_currentIndex + 1 < m_items.size(); }},
        {QStringLiteral("playlist.previous"), tr("Previous file"),
         [this](const QVariant &) { play(m_currentIndex - 1); }, [this] { return m_currentIndex > 0; }},
        {QStringLiteral("playlist.play"), tr("Play from the list"),
         [this](const QVariant &arg) { play(arg.toInt()); }, [this] { return !m_items.isEmpty(); }},
    };
    for (const Action &a : actions)
        if (auto r = registry.add(a); !r)
            return r;
    return {};
}

bool FolderPlaylist::isVideoFile(const QString &fileName)
{
    const qsizetype dot = fileName.lastIndexOf(QLatin1Char('.'));
    return dot > 0 && kVideoSuffixes.contains(fileName.mid(dot + 1).toLower());
}

void FolderPlaylist::naturalSort(QStringList &paths)
{
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    std::ranges::sort(paths, [&](const QString &a, const QString &b) {
        return collator.compare(QFileInfo(a).fileName(), QFileInfo(b).fileName()) < 0;
    });
}

void FolderPlaylist::onLocationChanged()
{
    const QString location = m_backend->state()->mediaLocation();
    if (location.isEmpty() || location.contains(QLatin1String("://"))) {
        // Stopped, or a stream: keep the list, nothing is current in it.
        updateCurrentIndex();
        return;
    }
    const QString folder = QFileInfo(location).absolutePath();
    if (folder == m_folder && m_items.contains(QFileInfo(location).absoluteFilePath())) {
        updateCurrentIndex();
        return;
    }
    m_folder = folder;
    const quint64 generation = ++m_generation;
    // The destructor waits for the scanner, so `this` outlives the task;
    // a queued call to a destroyed object is dropped by Qt.
    m_scanner.start([this, folder, generation] {
        QStringList items = scanFolder(folder);
        QMetaObject::invokeMethod(this, [this, items = std::move(items), generation] {
            if (generation == m_generation)
                setItems(items);
        }, Qt::QueuedConnection);
    });
}

void FolderPlaylist::play(int index)
{
    if (index < 0 || index >= m_items.size())
        return;
    m_actions->trigger(QStringLiteral("file.open"), m_items.at(index));
}

void FolderPlaylist::setItems(const QStringList &items)
{
    if (items != m_items) {
        m_items = items;
        Q_EMIT itemsChanged();
    }
    updateCurrentIndex();
}

void FolderPlaylist::updateCurrentIndex()
{
    const QString location = m_backend->state()->mediaLocation();
    const int index = location.isEmpty() ? -1 : int(m_items.indexOf(QFileInfo(location).absoluteFilePath()));
    if (index == m_currentIndex)
        return;
    m_currentIndex = index;
    Q_EMIT currentIndexChanged();
}

} // namespace oc
