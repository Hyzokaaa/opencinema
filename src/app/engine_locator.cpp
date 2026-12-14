// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "engine_locator.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>

namespace oc {

std::optional<EngineCommand> findSubtitleEngine()
{
    if (const QString env = qEnvironmentVariable("OC_SUBTITLE_ENGINE"); !env.isEmpty()) {
        QStringList parts = QProcess::splitCommand(env);
        if (!parts.isEmpty()) {
            const QString program = parts.takeFirst();
            return EngineCommand{program, parts};
        }
    }
    const QString exe = QStringLiteral("subhunter-engine")
#ifdef Q_OS_WIN
                        + QStringLiteral(".exe")
#endif
        ;
    const QString bundled = QCoreApplication::applicationDirPath() + QStringLiteral("/subhunter-engine/") + exe;
    if (QFileInfo(bundled).isExecutable())
        return EngineCommand{bundled, {}};
    if (const QString onPath = QStandardPaths::findExecutable(QStringLiteral("subhunter-engine")); !onPath.isEmpty())
        return EngineCommand{onPath, {}};
    return std::nullopt;
}

} // namespace oc
