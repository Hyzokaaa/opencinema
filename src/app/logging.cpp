// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "logging.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QMutex>
#include <QStandardPaths>

#include <cstdio>

namespace oc {

namespace {

constexpr qint64 kMaxBytes = 5 * 1024 * 1024;
constexpr int kKeepFiles = 3;

QMutex g_mutex;
QFile *g_file = nullptr;
QtMessageHandler g_previous = nullptr;

void rotate(const QString &path)
{
    if (QFileInfo(path).size() < kMaxBytes)
        return;
    QFile::remove(QStringLiteral("%1.%2").arg(path).arg(kKeepFiles));
    for (int i = kKeepFiles - 1; i >= 1; --i)
        QFile::rename(QStringLiteral("%1.%2").arg(path).arg(i), QStringLiteral("%1.%2").arg(path).arg(i + 1));
    QFile::rename(path, path + QStringLiteral(".1"));
}

char levelTag(QtMsgType type)
{
    switch (type) {
    case QtDebugMsg:
        return 'D';
    case QtInfoMsg:
        return 'I';
    case QtWarningMsg:
        return 'W';
    case QtCriticalMsg:
        return 'C';
    case QtFatalMsg:
        return 'F';
    }
    return '?';
}

void handler(QtMsgType type, const QMessageLogContext &context, const QString &message)
{
    {
        // Small buffered appends; flushed on warnings so crashes keep them.
        QMutexLocker lock(&g_mutex);
        if (g_file) {
            const QByteArray line = QStringLiteral("%1 %2 %3: %4\n")
                                        .arg(QDateTime::currentDateTime().toString(Qt::ISODateWithMs))
                                        .arg(QLatin1Char(levelTag(type)))
                                        .arg(QLatin1String(context.category ? context.category : "default"), message)
                                        .toUtf8();
            g_file->write(line);
            if (type >= QtWarningMsg)
                g_file->flush();
        }
    }
    if (g_previous)
        g_previous(type, context, message);
}

} // namespace

QString installLogging()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + QStringLiteral("/logs");
    QDir().mkpath(dir);
    const QString path = dir + QStringLiteral("/opencinema.log");
    rotate(path);

    auto *file = new QFile(path);
    if (!file->open(QIODevice::Append | QIODevice::Text)) {
        delete file;
        file = nullptr;
    }
    {
        QMutexLocker lock(&g_mutex);
        g_file = file;
    }
    g_previous = qInstallMessageHandler(handler);
    return file ? path : QString();
}

} // namespace oc
