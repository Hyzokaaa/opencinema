// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "self_test.h"

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDir>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QUrl>
#include <QtQml/qqmlextensionplugin.h>

#include <clocale>
#include <cstring>
#include <memory>

Q_IMPORT_QML_PLUGIN(OpenCinema_MpvPlugin)

namespace {

bool hasArg(int argc, char **argv, const char *flag)
{
    for (int i = 1; i < argc; ++i)
        if (std::strcmp(argv[i], flag) == 0)
            return true;
    return false;
}

} // namespace

int main(int argc, char **argv)
{
    QCoreApplication::setApplicationName(QStringLiteral("OpenCinema"));
    QCoreApplication::setApplicationVersion(QStringLiteral(OC_VERSION));
    QCoreApplication::setOrganizationName(QStringLiteral("OpenCinema"));

    // Self-test must work without a display (CI), so it never creates a
    // QGuiApplication.
    const bool selfTest = hasArg(argc, argv, "--self-test");

    if (!selfTest) {
        // mpv's VA-API interop needs EGL; Qt's xcb default is GLX.
        if (qEnvironmentVariableIsEmpty("QT_XCB_GL_INTEGRATION"))
            qputenv("QT_XCB_GL_INTEGRATION", "xcb_egl");
        // The libmpv render API used here is OpenGL only.
        QQuickWindow::setGraphicsApi(QSGRendererInterface::OpenGL);
    }

    std::unique_ptr<QCoreApplication> app = selfTest
        ? std::make_unique<QCoreApplication>(argc, argv)
        : std::make_unique<QGuiApplication>(argc, argv);

    // mpv refuses to start unless numbers are formatted the C way.
    std::setlocale(LC_NUMERIC, "C");

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("OpenCinema video player (phase 0 spike)"));
    parser.addHelpOption();
    parser.addVersionOption();
    QCommandLineOption selfTestOpt(QStringLiteral("self-test"),
                                   QStringLiteral("Run a headless playback check and print a JSON report."));
    QCommandLineOption cyclesOpt(QStringLiteral("cycles"),
                                 QStringLiteral("Open and close the video <n> times, then quit."),
                                 QStringLiteral("n"), QStringLiteral("0"));
    QCommandLineOption hwdecOpt(QStringLiteral("hwdec"),
                                QStringLiteral("mpv hwdec mode (default auto-safe)."),
                                QStringLiteral("mode"), QStringLiteral("auto-safe"));
    parser.addOptions({selfTestOpt, cyclesOpt, hwdecOpt});
    parser.addPositionalArgument(QStringLiteral("file"), QStringLiteral("Video file or URL to play."));
    parser.process(*app);

    if (selfTest)
        return oc::runSelfTest(15000);

    QUrl source;
    if (!parser.positionalArguments().isEmpty())
        source = QUrl::fromUserInput(parser.positionalArguments().constFirst(), QDir::currentPath(),
                                     QUrl::AssumeLocalFile);

    QQmlApplicationEngine engine;
    engine.setInitialProperties({
        {QStringLiteral("source"), source},
        {QStringLiteral("hwdec"), parser.value(hwdecOpt)},
        {QStringLiteral("cycles"), parser.value(cyclesOpt).toInt()},
    });
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, app.get(),
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("OpenCinema.App", "Main");

    return QCoreApplication::exec();
}
