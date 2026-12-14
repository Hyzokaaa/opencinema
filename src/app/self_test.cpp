// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "self_test.h"

#include "mpv_backend.h"
#include "player_state.h"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTimer>

#include <cstdio>

namespace oc {

int runSelfTest(int timeoutMs)
{
    QJsonObject report;
    report.insert(QStringLiteral("app_version"), QCoreApplication::applicationVersion());
    report.insert(QStringLiteral("qt_version"), QString::fromLatin1(qVersion()));

    auto finish = [&report](bool ok, const QString &reason) {
        report.insert(QStringLiteral("ok"), ok);
        if (!reason.isEmpty())
            report.insert(QStringLiteral("reason"), reason);
        const QByteArray json = QJsonDocument(report).toJson(QJsonDocument::Indented);
        std::fwrite(json.constData(), 1, size_t(json.size()), stdout);
        std::fflush(stdout);
        return ok ? 0 : 1;
    };

    MpvBackend::Options options;
    options.headless = true;
    auto backend = MpvBackend::create(options);
    if (!backend)
        return finish(false, backend.error().message);
    MpvBackend *player = backend->get();

    QString failure;
    QElapsedTimer clock;
    clock.start();

    QObject::connect(player, &IPlayerBackend::endOfFile, player, [&] {
        report.insert(QStringLiteral("playback_ms"), double(clock.elapsed()));
        QCoreApplication::exit(0);
    });
    QObject::connect(player, &IPlayerBackend::playbackFailed, player, [&](const QString &message) {
        failure = message;
        QCoreApplication::exit(1);
    });
    QTimer::singleShot(timeoutMs, player, [&] {
        failure = QStringLiteral("timeout");
        QCoreApplication::exit(1);
    });

    player->load(MediaSource{QStringLiteral("av://lavfi:testsrc=duration=1:size=320x240:rate=25")});

    const int exitCode = QCoreApplication::exec();
    report.insert(QStringLiteral("mpv-version"), player->state()->engineVersion());
    report.insert(QStringLiteral("ffmpeg-version"), player->state()->ffmpegVersion());
    return finish(exitCode == 0, failure);
}

} // namespace oc
