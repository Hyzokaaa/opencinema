// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "self_test.h"

#include "engine_locator.h"
#include "mpv_backend.h"
#include "player_state.h"

#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTimer>

#include <cstdio>

namespace ol {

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
    if (exitCode != 0)
        return finish(false, failure);

    // The subtitle engine shipped with the package (if any) must start.
    const auto command = findSubtitleEngine();
    QJsonObject engine{{QStringLiteral("found"), command.has_value()}};
    if (command) {
        engine.insert(QStringLiteral("program"), command->program);
        EngineCommand withData = *command;
        withData.environment << QStringLiteral("SUBHUNTER_DATA_DIR=") + QDir::tempPath()
                                    + QStringLiteral("/openlumiere-self-test-engine");
        EngineClient client(withData);
        QString engineError;
        client.warmUp().then(&client, [&](const Result<void> &r) {
            if (!r)
                engineError = r.error().message;
            QCoreApplication::exit(r ? 0 : 1);
        });
        QTimer::singleShot(timeoutMs, &client, [&] {
            engineError = QStringLiteral("engine timeout");
            QCoreApplication::exit(1);
        });
        const bool started = QCoreApplication::exec() == 0;
        engine.insert(QStringLiteral("started"), started);
        engine.insert(QStringLiteral("sync"), client.canSync());
        report.insert(QStringLiteral("subtitle_engine"), engine);
        if (!started)
            return finish(false, QStringLiteral("subtitle engine: ") + engineError);
    } else {
        report.insert(QStringLiteral("subtitle_engine"), engine);
    }
    return finish(true, {});
}

} // namespace ol
