// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

// Runs one Flatpak self-update by hand, as "Update now" does in the app:
//   flatpak run --command=<build>/bin/flatpak_update <app id> [relaunch command…]
// It must run inside the app's sandbox (the portal updates the calling app)
// and the app's remote must hold a newer commit. Not part of ctest.
#include "update_installer.h"

#include <QCoreApplication>
#include <QTextStream>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QStringList relaunch = app.arguments().mid(1);
    if (relaunch.isEmpty())
        relaunch = {QStringLiteral("true")};
    auto installer = ol::createFlatpakUpdateInstaller(relaunch);
    QTextStream out(stdout);
    int code = 1;
    installer->install({}, {}, [&out](double p) { out << "progress " << qRound(p * 100) << "%\n" << Qt::flush; })
        .then(&app, [&](const ol::Result<void> &done) {
            if (done) {
                out << "updated, relaunched: " << relaunch.join(u' ') << "\n";
                code = 0;
            } else {
                out << "failed: " << done.error().message << "\n";
            }
            app.quit();
        });
    app.exec();
    return code;
}
