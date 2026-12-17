// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "frame_capture.h"

#include "action_registry.h"
#include "i_player_backend.h"
#include "osd.h"
#include "player_state.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFuture>
#include <QPromise>
#include <QRegularExpression>
#include <QThreadPool>
#include <QUrl>

#include <cmath>
#include <memory>

namespace ol {

namespace {

// Copies by writing into `target` (no temporary file next to it, no
// rename: a portal document allows neither), then removes `source`.
bool moveInto(const QString &source, const QString &target)
{
    QFile in(source);
    QFile out(target);
    bool ok = in.open(QIODevice::ReadOnly) && out.open(QIODevice::WriteOnly | QIODevice::Truncate);
    while (ok && !in.atEnd()) {
        const QByteArray chunk = in.read(1 << 20);
        ok = !chunk.isEmpty() && out.write(chunk) == chunk.size();
    }
    ok = ok && out.flush();
    in.close();
    out.close();
    QFile::remove(source);
    return ok;
}

QString localPath(const QVariant &location)
{
    if (location.metaType() == QMetaType::fromType<QUrl>())
        return location.toUrl().toLocalFile();
    const QString text = location.toString().trimmed();
    if (text.startsWith(QLatin1String("file://")))
        return QUrl(text).toLocalFile();
    return text.contains(QLatin1String("://")) ? QString() : text;
}

} // namespace

FrameCapture::FrameCapture(IPlayerBackend *backend, Osd *osd, QString scratchDirectory, QObject *parent)
    : QObject(parent)
    , m_backend(backend)
    , m_osd(osd)
    , m_scratchDirectory(std::move(scratchDirectory))
{
}

QString FrameCapture::fileName(const QString &location, const QString &title, double position)
{
    QString base;
    if (!location.contains(QLatin1String("://")) || location.startsWith(QLatin1String("file://")))
        base = QFileInfo(location.startsWith(QLatin1String("file://")) ? QUrl(location).toLocalFile() : location)
                   .completeBaseName();
    if (base.isEmpty())
        base = title;
    static const QRegularExpression unsafe(QStringLiteral(R"([\\/:*?"<>|\x00-\x1f]+)"));
    base = base.replace(unsafe, QStringLiteral(" ")).simplified();
    if (base.isEmpty())
        base = QStringLiteral("Frame");
    const int seconds = position > 0 ? int(std::floor(position)) : 0;
    return QStringLiteral("%1 %2-%3-%4.png")
        .arg(base)
        .arg(seconds / 3600, 2, 10, QLatin1Char('0'))
        .arg(seconds / 60 % 60, 2, 10, QLatin1Char('0'))
        .arg(seconds % 60, 2, 10, QLatin1Char('0'));
}

Result<void> FrameCapture::registerInto(ActionRegistry &registry)
{
    Action action{QStringLiteral("video.saveFrame"), QStringLiteral(QT_TR_NOOP("Save frame")),
                  [this](const QVariant &arg) { save(localPath(arg)); },
                  [this] { return m_backend->state()->hasMedia() && m_backend->state()->videoWidth() > 0; }};
    action.context = staticMetaObject.className(); // titles translate live
    return registry.add(action);
}

void FrameCapture::save(const QString &target)
{
    if (target.isEmpty())
        return;
    const QString suffix = QFileInfo(target).suffix().isEmpty() ? QStringLiteral("png") : QFileInfo(target).suffix();
    const QString scratch = QDir(m_scratchDirectory)
                                .filePath(QStringLiteral("frame-%1-%2.%3")
                                              .arg(QCoreApplication::applicationPid())
                                              .arg(++m_count)
                                              .arg(suffix.toLower()));
    const QString name = QFileInfo(target).fileName();
    m_backend->saveFrame(scratch).then(this, [this, scratch, target, name](const Result<void> &made) {
        if (!made) {
            m_osd->show(tr("Could not save the frame: %1").arg(made.error().message));
            Q_EMIT finished(target, false);
            return;
        }
        // Off the GUI thread: the target may be slow (a portal, a network folder).
        auto copy = std::make_shared<QPromise<bool>>();
        QFuture<bool> copied = copy->future();
        QThreadPool::globalInstance()->start([copy, scratch, target] {
            copy->start();
            copy->addResult(moveInto(scratch, target));
            copy->finish();
        });
        copied.then(this, [this, target, name](bool ok) {
            m_osd->show(ok ? tr("Frame saved: %1").arg(name) : tr("Could not save the frame"));
            Q_EMIT finished(target, ok);
        });
    });
}

} // namespace ol
