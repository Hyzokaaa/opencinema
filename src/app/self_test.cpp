// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "self_test.h"

#include "mpv_handle.h"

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

    QString error;
    auto mpv = MpvHandle::create(
        {
            {"vo", "null"},
            {"ao", "null"},
            {"config", "no"},
            {"terminal", "no"},
            {"idle", "yes"},
        },
        &error);
    if (!mpv)
        return finish(false, error);

    int exitCode = 1;
    QString failure;
    QElapsedTimer clock;
    clock.start();

    QObject::connect(mpv.get(), &MpvHandle::propertyChanged, mpv.get(),
                     [&report](const QByteArray &name, const QVariant &value) {
                         if (value.isValid())
                             report.insert(QString::fromUtf8(name), QJsonValue::fromVariant(value));
                     });
    QObject::connect(mpv.get(), &MpvHandle::requestFailed, mpv.get(),
                     [&failure](const QString &what, const QString &err) {
                         failure = what + QStringLiteral(": ") + err;
                         QCoreApplication::exit(1);
                     });
    QObject::connect(mpv.get(), &MpvHandle::endFile, mpv.get(), [&](int reason, int err) {
        report.insert(QStringLiteral("playback_ms"), double(clock.elapsed()));
        if (reason == 0 /* MPV_END_FILE_REASON_EOF */) {
            QCoreApplication::exit(0);
        } else {
            failure = QStringLiteral("end-file reason %1, error %2").arg(reason).arg(err);
            QCoreApplication::exit(1);
        }
    });

    for (const char *p : {"mpv-version", "ffmpeg-version"})
        mpv->observeProperty(p);

    mpv->commandAsync({"loadfile", "av://lavfi:testsrc=duration=1:size=320x240:rate=25"});

    QTimer::singleShot(timeoutMs, [&failure] {
        failure = QStringLiteral("timeout");
        QCoreApplication::exit(1);
    });

    exitCode = QCoreApplication::exec();
    return finish(exitCode == 0, failure);
}

} // namespace oc
