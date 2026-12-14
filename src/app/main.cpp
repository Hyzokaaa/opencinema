// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "action_registry.h"
#include "data_paths.h"
#include "engine_client.h"
#include "folder_playlist.h"
#include "history_store.h"
#include "actions_vm.h"
#include "input_controller.h"
#include "keymap.h"
#include "logging.h"
#include "media_identifier.h"
#include "mpv_backend.h"
#include "osd.h"
#include "osd_vm.h"
#include "playback_actions.h"
#include "player_preferences.h"
#include "player_vm.h"
#include "playlist_vm.h"
#include "resume_service.h"
#include "self_test.h"
#include "settings_file.h"
#include "settings_store.h"
#include "subtitle_service.h"
#include "subtitles_vm.h"
#include "shell_vm.h"

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>
#include <QTranslator>
#include <QGuiApplication>
#include <QLibraryInfo>
#include <QLocale>
#include <QLoggingCategory>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QUrl>
#include <QtQml/qqmlextensionplugin.h>

#include <clocale>
#include <cstdio>
#include <cstring>
#include <memory>

#ifdef Q_OS_WIN
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

Q_IMPORT_QML_PLUGIN(OpenCinema_VideoPlugin)
Q_IMPORT_QML_PLUGIN(OpenCinema_VmPlugin)
Q_IMPORT_QML_PLUGIN(OpenCinema_UiPlugin)

Q_LOGGING_CATEGORY(lcApp, "oc.app")

namespace {

#ifdef Q_OS_WIN
// The executable is GUI-subsystem (no console window). When started from a
// terminal, borrow its console so --self-test, --help and logs still print.
// Redirected output (pipes, CI) already works and is left alone.
void attachParentConsole()
{
    if (GetFileType(GetStdHandle(STD_OUTPUT_HANDLE)) != FILE_TYPE_UNKNOWN)
        return;
    if (!AttachConsole(ATTACH_PARENT_PROCESS))
        return;
    FILE *stream = nullptr;
    freopen_s(&stream, "CONOUT$", "w", stdout);
    freopen_s(&stream, "CONOUT$", "w", stderr);
}
#endif

// The SubHunter engine: OC_SUBTITLE_ENGINE (a command line, for development,
// e.g. "python -m subhunter.engine"), else a "subhunter-engine" folder next
// to the executable, else one on PATH. None: no online search.
std::optional<oc::EngineCommand> findSubtitleEngine()
{
    if (const QString env = qEnvironmentVariable("OC_SUBTITLE_ENGINE"); !env.isEmpty()) {
        QStringList parts = QProcess::splitCommand(env);
        if (!parts.isEmpty()) {
            const QString program = parts.takeFirst();
            return oc::EngineCommand{program, parts};
        }
    }
    const QString exe = QStringLiteral("subhunter-engine")
#ifdef Q_OS_WIN
                        + QStringLiteral(".exe")
#endif
        ;
    const QString bundled = QCoreApplication::applicationDirPath() + QStringLiteral("/subhunter-engine/") + exe;
    if (QFileInfo(bundled).isExecutable())
        return oc::EngineCommand{bundled, {}};
    if (const QString onPath = QStandardPaths::findExecutable(QStringLiteral("subhunter-engine")); !onPath.isEmpty())
        return oc::EngineCommand{onPath, {}};
    return std::nullopt;
}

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
#ifdef Q_OS_WIN
    attachParentConsole();
#endif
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

    QTranslator appTranslator;
    QTranslator qtTranslator;

    // mpv refuses to start unless numbers are formatted the C way.
    std::setlocale(LC_NUMERIC, "C");

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("OpenCinema video player"));
    parser.addHelpOption();
    parser.addVersionOption();
    QCommandLineOption selfTestOpt(QStringLiteral("self-test"),
                                   QStringLiteral("Run a headless playback check and print a JSON report."));
    QCommandLineOption cyclesOpt(QStringLiteral("cycles"),
                                 QStringLiteral("Open and close the video <n> times, then quit."),
                                 QStringLiteral("n"), QStringLiteral("0"));
    QCommandLineOption hwdecOpt(QStringLiteral("hwdec"),
                                QStringLiteral("mpv hwdec mode for this run (overrides the setting)."),
                                QStringLiteral("mode"));
    parser.addOptions({selfTestOpt, cyclesOpt, hwdecOpt});
    parser.addPositionalArgument(QStringLiteral("file"), QStringLiteral("Video file or URL to play."));
    parser.process(*app);

    if (selfTest)
        return oc::runSelfTest(15000);

    const QString dataDir = oc::dataDirectory();
    const QString logFile = oc::installLogging(dataDir);
    qCInfo(lcApp).noquote() << "OpenCinema" << QCoreApplication::applicationVersion() << "log:" << logFile
                            << (oc::isPortable() ? "(portable)" : "");

    // Small file, read once before any window exists.
    oc::SettingsStore settings;
    oc::SettingsFile settingsFile(&settings, dataDir + QStringLiteral("/settings.json"));
    settingsFile.load();

    // UI language: the setting, else the system's; English when there is no
    // translation. Before anything registers action titles.
    {
        const QString chosen = settings.stringValue(oc::settings::kUiLanguage);
        const QLocale locale = chosen.isEmpty() ? QLocale() : QLocale(chosen);
        if (appTranslator.load(locale, QStringLiteral("opencinema"), QStringLiteral("_"), QStringLiteral(":/i18n")))
            QCoreApplication::installTranslator(&appTranslator);
        // Qt's own texts (file dialog buttons…), where Qt ships them.
        if (qtTranslator.load(locale, QStringLiteral("qtbase"), QStringLiteral("_"),
                              QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
            QCoreApplication::installTranslator(&qtTranslator);
        qCInfo(lcApp).noquote() << "UI language:" << locale.uiLanguages().join(QLatin1Char(','))
                                << (appTranslator.isEmpty() ? "(English)" : "(translated)");
    }

    QUrl source;
    if (!parser.positionalArguments().isEmpty())
        source = QUrl::fromUserInput(parser.positionalArguments().constFirst(), QDir::currentPath(),
                                     QUrl::AssumeLocalFile);

    // Composition root: the only place that knows every concrete type.
    oc::MpvBackend::Options backendOptions;
    backendOptions.hwdec = parser.isSet(hwdecOpt) ? parser.value(hwdecOpt)
                                                  : settings.stringValue(oc::settings::kHwdec);
    backendOptions.subtitleLanguages = settings.stringValue(oc::settings::kSubtitleLanguages);
    // OC_MPV_LOG_LEVEL=v (or debug) for diagnostics.
    backendOptions.logLevel = qEnvironmentVariable("OC_MPV_LOG_LEVEL", QStringLiteral("warn")).toUtf8();
    auto backend = oc::MpvBackend::create(backendOptions);
    if (!backend) {
        qCCritical(lcApp).noquote() << "cannot start the playback engine:" << backend.error().message;
        return 1;
    }
    oc::IPlayerBackend *engineBackend = backend->get();

    oc::PlayerPreferences preferences(&settings, engineBackend);
    oc::ActionRegistry actions;
    oc::Osd osd;
    oc::MediaIdentifier identifier;
    oc::HistoryStore history(dataDir + QStringLiteral("/history.sqlite"));
    oc::ResumeService resume(engineBackend, &history, &identifier, &settings, &osd);
    oc::PlaybackActions playbackActions(engineBackend, &osd);
    oc::ShellVm shell;
    oc::FolderPlaylist playlist(engineBackend, &actions);
    auto engineCommand = findSubtitleEngine();
    // The engine's logs and caches live with ours (and stay writable in a
    // sandbox), apart from a standalone SubHunter's ~/.subhunter.
    if (engineCommand)
        engineCommand->environment << QStringLiteral("SUBHUNTER_DATA_DIR=") + dataDir + QStringLiteral("/subhunter");
    qCInfo(lcApp).noquote() << "subtitle engine:" << (engineCommand ? engineCommand->program : QStringLiteral("none"));
    oc::EngineClient subtitleEngine(engineCommand);
    oc::SubtitleService subtitleService(&subtitleEngine, engineBackend, &settings, &osd,
                                        dataDir + QStringLiteral("/subtitles"));
    for (auto r : {playbackActions.registerInto(actions), shell.registerInto(actions), playlist.registerInto(actions),
                   subtitleService.registerInto(actions)}) {
        if (!r) {
            qCCritical(lcApp).noquote() << "action setup:" << r.error().message;
            return 1;
        }
    }
    const oc::Keymap keymap = oc::Keymap::defaults();
    oc::InputController input(&keymap, &actions);

    oc::PlayerVm player(engineBackend);
    oc::OsdVm osdVm(&osd);
    oc::ActionsVm actionsVm(&actions, &keymap);
    oc::PlaylistVm playlistVm(&playlist);
    oc::SubtitlesVm subtitlesVm(&subtitleService);

    QQmlApplicationEngine engine;
    engine.setInitialProperties({
        {QStringLiteral("player"), QVariant::fromValue(&player)},
        {QStringLiteral("shell"), QVariant::fromValue(&shell)},
        {QStringLiteral("osd"), QVariant::fromValue(&osdVm)},
        {QStringLiteral("actions"), QVariant::fromValue(&actionsVm)},
        {QStringLiteral("playlist"), QVariant::fromValue(&playlistVm)},
        {QStringLiteral("subtitles"), QVariant::fromValue(&subtitlesVm)},
        {QStringLiteral("source"), source},
        {QStringLiteral("cycles"), parser.value(cyclesOpt).toInt()},
    });
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, app.get(),
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("OpenCinema.Ui", "Main");
    if (engine.rootObjects().isEmpty())
        return 1;
    // All keyboard and mouse shortcuts go through one window-level filter.
    QObject *window = engine.rootObjects().constFirst();
    window->installEventFilter(&input);
    // The side panel scrolls with the wheel; elsewhere the wheel is volume.
    if (auto *panel = window->findChild<QQuickItem *>(QStringLiteral("sidePanel"))) {
        input.setWheelPassThrough([panel](QPointF pos) {
            return panel->isVisible() && panel->contains(panel->mapFromScene(pos));
        });
    }

    return QCoreApplication::exec();
}
