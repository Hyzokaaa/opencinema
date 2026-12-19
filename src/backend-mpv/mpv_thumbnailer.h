// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "i_thumbnailer.h"
#include "result.h"

#include <QTimer>

#include <cmath>
#include <memory>

namespace ol {

class MpvHandle;

// Thumbnails from a second, hidden libmpv: no window, no sound, no
// subtitles, software decoding of small pictures (scaled down before they
// are taken). It jumps to the keyframe nearest the time asked: fast, and
// close enough for a preview.
class MpvThumbnailer final : public IThumbnailer
{
    Q_OBJECT

public:
    static constexpr int kWidth = 240;

    static Result<std::unique_ptr<MpvThumbnailer>> create(QObject *parent = nullptr);
    ~MpvThumbnailer() override;

    void setSource(const QString &location) override;
    void request(double seconds) override;

private:
    explicit MpvThumbnailer(std::shared_ptr<MpvHandle> handle, QObject *parent);
    void next();
    void take();
    void finish();

    std::shared_ptr<MpvHandle> m_handle;
    QString m_source;
    bool m_loaded = false;
    bool m_busy = false;
    bool m_waitingForFrame = false;
    double m_pending = std::nan("");
    double m_current = 0;
    quint64 m_generation = 0; // a new source drops answers for the old one
    QTimer m_watchdog;        // a seek that never restarts frees the queue
};

} // namespace ol
