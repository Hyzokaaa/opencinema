// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "result.h"

#include <QFuture>
#include <QString>
#include <QThreadPool>

namespace ol {

// Identity of a media file that survives renames and moves: the OpenSubtitles
// hash (file size + sum of the first and last 64 KiB as little-endian
// 64-bit words). Also what subtitle providers match on.
struct MediaKey
{
    QString hash;   // 16 hex digits; for non-files: "url:" + location
    qint64 size = 0;

    bool isValid() const { return !hash.isEmpty(); }
    friend bool operator==(const MediaKey &, const MediaKey &) = default;
};

class MediaIdentifier
{
public:
    static constexpr qint64 kChunkSize = 64 * 1024;

    MediaIdentifier();
    ~MediaIdentifier();

    // Hashes on a worker thread. Locations that are not local files
    // (streams, av://) get a key derived from the location itself.
    QFuture<Result<MediaKey>> identify(const QString &location);

    // Whether a local file exists, answered from the worker thread.
    QFuture<bool> ifExists(const QString &path);

    // The blocking computation, for the worker and for tests.
    static Result<MediaKey> computeNow(const QString &location);

private:
    QThreadPool m_pool;
};

} // namespace ol
