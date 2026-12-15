// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "media_identifier.h"

#include <QFile>
#include <QPromise>
#include <QtEndian>

namespace ol {

namespace {

quint64 sumWords(const QByteArray &chunk)
{
    quint64 sum = 0;
    const qsizetype words = chunk.size() / 8;
    for (qsizetype i = 0; i < words; ++i)
        sum += qFromLittleEndian<quint64>(chunk.constData() + i * 8);
    return sum;
}

bool isLocalPath(const QString &location)
{
    return !location.contains(QLatin1String("://"));
}

} // namespace

MediaIdentifier::MediaIdentifier()
{
    m_pool.setMaxThreadCount(1);
}

MediaIdentifier::~MediaIdentifier()
{
    m_pool.waitForDone();
}

Result<MediaKey> MediaIdentifier::computeNow(const QString &location)
{
    if (location.isEmpty())
        return fail(Error::Code::InvalidArgument, QStringLiteral("empty location"));
    if (!isLocalPath(location))
        return MediaKey{QStringLiteral("url:") + location, 0};

    QFile file(location);
    if (!file.open(QIODevice::ReadOnly))
        return fail(Error::Code::NotFound, QStringLiteral("%1: %2").arg(location, file.errorString()));
    const qint64 size = file.size();
    if (size < kChunkSize)
        return fail(Error::Code::Unsupported, QStringLiteral("%1: too small to identify").arg(location));

    quint64 hash = quint64(size);
    hash += sumWords(file.read(kChunkSize));
    if (!file.seek(size - kChunkSize))
        return fail(Error::Code::Engine, file.errorString());
    hash += sumWords(file.read(kChunkSize));
    return MediaKey{QStringLiteral("%1").arg(hash, 16, 16, QLatin1Char('0')), size};
}

QFuture<bool> MediaIdentifier::ifExists(const QString &path)
{
    auto promise = std::make_shared<QPromise<bool>>();
    QFuture<bool> future = promise->future();
    promise->start();
    m_pool.start([promise, path] {
        promise->addResult(QFile::exists(path));
        promise->finish();
    });
    return future;
}

QFuture<Result<MediaKey>> MediaIdentifier::identify(const QString &location)
{
    auto promise = std::make_shared<QPromise<Result<MediaKey>>>();
    QFuture<Result<MediaKey>> future = promise->future();
    promise->start();
    m_pool.start([promise, location] {
        promise->addResult(computeNow(location));
        promise->finish();
    });
    return future;
}

} // namespace ol
