// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "data_paths.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>

namespace ol {

bool isPortable()
{
    return QFileInfo::exists(QCoreApplication::applicationDirPath() + QStringLiteral("/portable.flag"));
}

QString dataDirectory()
{
    const QString dir = isPortable()
                            ? QCoreApplication::applicationDirPath() + QStringLiteral("/data")
                            : QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QDir().mkpath(dir);
    return dir;
}

bool adoptRegularSettings(const QString &dataDir)
{
    const QString mine = dataDir + QStringLiteral("/settings.json");
    if (!QStringLiteral(OL_APP_ID).endsWith(QLatin1String(".Devel")) || QFileInfo::exists(mine))
        return false;
    // The regular Flatpak's data folder, readable through the manifest.
    const QString regular = QDir::homePath()
                            + QStringLiteral("/.var/app/io.github.hyzokaaa.OpenLumiere/data/OpenLumiere/OpenLumiere/settings.json");
    return QFileInfo::exists(regular) && QFile::copy(regular, mine);
}

} // namespace ol
