// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "folder_playlist.h"

#include "action_registry.h"
#include "i_player_backend.h"
#include "player_state.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMetaObject>

#include <algorithm>

#ifdef Q_OS_LINUX
#include <sys/xattr.h>
#endif

namespace ol {

namespace {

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

struct Scan {
    QString location; // where the file really is, when known
    QStringList items;
};

} // namespace

QString FolderPlaylist::portalHostPath(const QString &location)
{
#ifdef Q_OS_LINUX
    // A file picked through the Flatpak file chooser comes as a document
    // portal path (/run/user/<uid>/doc/<id>/<name>) whose folder holds only
    // that file. The portal says where it really is; when the sandbox can
    // read that place too, the real folder gives the real list.
    if (!location.contains(QLatin1String("/doc/")))
        return {};
    const QByteArray path = QFile::encodeName(location);
    char buffer[4096];
    const ssize_t n = getxattr(path.constData(), "user.document-portal.host-path", buffer, sizeof buffer);
    if (n <= 0)
        return {};
    const QString host = QFile::decodeName(QByteArray(buffer, n).chopped(buffer[n - 1] == '\0' ? 1 : 0));
    if (QFileInfo(host).isReadable())
        return host;
#else
    Q_UNUSED(location);
#endif
    return {};
}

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
        {QStringLiteral("playlist.next"), QStringLiteral(QT_TR_NOOP("Next file")), [this](const QVariant &) { play(m_currentIndex + 1); },
         [this] { return m_currentIndex >= 0 && m_currentIndex + 1 < m_items.size(); }},
        {QStringLiteral("playlist.previous"), QStringLiteral(QT_TR_NOOP("Previous file")),
         [this](const QVariant &) { play(m_currentIndex - 1); }, [this] { return m_currentIndex > 0; }},
        {QStringLiteral("playlist.play"), QStringLiteral(QT_TR_NOOP("Play from the list")),
         [this](const QVariant &arg) { play(arg.toInt()); }, [this] { return !m_items.isEmpty(); }},
    };
    for (Action a : actions) {
        a.context = staticMetaObject.className(); // titles translate live
        if (auto r = registry.add(a); !r)
            return r;
    }
    return {};
}

bool FolderPlaylist::isVideoFile(const QString &fileName)
{
    const qsizetype dot = fileName.lastIndexOf(QLatin1Char('.'));
    return dot > 0 && kVideoSuffixes.contains(fileName.mid(dot + 1).toLower());
}

void FolderPlaylist::naturalSort(QStringList &paths)
{
    // Our own comparison: QCollator's numeric mode needs ICU, which not every
    // Qt build has, and then "Ep 10" would sort before "Ep 2".
    std::ranges::stable_sort(paths, [](const QString &a, const QString &b) {
        return naturalCompare(QFileInfo(a).fileName(), QFileInfo(b).fileName()) < 0;
    });
}

int FolderPlaylist::naturalCompare(QStringView a, QStringView b)
{
    qsizetype i = 0;
    qsizetype j = 0;
    while (i < a.size() && j < b.size()) {
        if (a[i].isDigit() && b[j].isDigit()) {
            // Compare the whole numbers: skip leading zeros, longer is bigger,
            // then digit by digit.
            qsizetype si = i;
            qsizetype sj = j;
            while (i < a.size() && a[i].isDigit())
                ++i;
            while (j < b.size() && b[j].isDigit())
                ++j;
            QStringView na = a.sliced(si, i - si);
            QStringView nb = b.sliced(sj, j - sj);
            while (na.size() > 1 && na.front() == u'0')
                na = na.sliced(1);
            while (nb.size() > 1 && nb.front() == u'0')
                nb = nb.sliced(1);
            if (na.size() != nb.size())
                return na.size() < nb.size() ? -1 : 1;
            if (const int c = na.compare(nb); c != 0)
                return c;
            continue;
        }
        const QChar ca = a[i].toCaseFolded();
        const QChar cb = b[j].toCaseFolded();
        if (ca != cb)
            return ca < cb ? -1 : 1;
        ++i;
        ++j;
    }
    if (i < a.size())
        return 1;
    if (j < b.size())
        return -1;
    return 0;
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
    m_scanner.start([this, location, generation] {
        Scan scan;
        scan.location = portalHostPath(location);
        const QString real = scan.location.isEmpty() ? location : scan.location;
        scan.items = scanFolder(QFileInfo(real).absolutePath());
        QMetaObject::invokeMethod(this, [this, location, scan = std::move(scan), generation] {
            if (generation != m_generation)
                return;
            m_portalLocation = scan.location.isEmpty() ? QString() : location;
            m_hostLocation = scan.location;
            setItems(scan.items);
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
    QString location = m_backend->state()->mediaLocation();
    if (!m_portalLocation.isEmpty() && location == m_portalLocation)
        location = m_hostLocation;
    const int index = location.isEmpty() ? -1 : int(m_items.indexOf(QFileInfo(location).absoluteFilePath()));
    if (index == m_currentIndex)
        return;
    m_currentIndex = index;
    Q_EMIT currentIndexChanged();
}

} // namespace ol
