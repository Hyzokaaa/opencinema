// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

// QML component tests: the real view-models over FakePlayerBackend.

#include "action_registry.h"
#include "actions_vm.h"
#include "fake_player_backend.h"
#include "folder_playlist.h"
#include "keymap.h"
#include "osd.h"
#include "playback_actions.h"
#include "player_state.h"
#include "player_vm.h"
#include "playlist_vm.h"
#include "shell_vm.h"

#include <QDir>
#include <QFile>
#include <QQmlContext>
#include <QTemporaryDir>
#include <QQmlEngine>
#include <QtQml/qqmlextensionplugin.h>
#include <QtQuickTest/quicktest.h>

Q_IMPORT_QML_PLUGIN(OpenCinema_VideoPlugin)
Q_IMPORT_QML_PLUGIN(OpenCinema_VmPlugin)
Q_IMPORT_QML_PLUGIN(OpenCinema_UiPlugin)

namespace oc {

// Exposed to QML as `fixture`.
class Fixture : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString shotsDir READ shotsDir CONSTANT)

public:
    Fixture()
        : m_playback(&m_backend, &m_osd)
        , m_keymap(Keymap::defaults())
        , m_player(&m_backend)
        , m_actionsVm(&m_registry, &m_keymap)
        , m_playlist(&m_backend, &m_registry)
        , m_playlistVm(&m_playlist)
    {
        m_playback.registerInto(m_registry);
        m_shell.registerInto(m_registry);
        m_playlist.registerInto(m_registry);
        for (const char *name : {"Heavenly Delusion 01.mkv", "Heavenly Delusion 02.mkv", "Heavenly Delusion 03.mkv"}) {
            QFile f(QDir(m_folder.path()).absoluteFilePath(QString::fromLatin1(name)));
            f.open(QIODevice::WriteOnly);
        }
    }

    // A loaded file with two audio and two subtitle tracks, panel closed.
    Q_INVOKABLE void reset()
    {
        m_backend.stop();
        m_backend.setSpeed(1.0);
        m_backend.setVolume(100.0);
        m_backend.setMuted(false);
        if (m_shell.panel() != ShellVm::Panel::None)
            m_registry.trigger(QStringLiteral("view.closePanel"));
        m_backend.load(MediaSource{QDir(m_folder.path()).absoluteFilePath(QStringLiteral("Heavenly Delusion 01.mkv"))});
        m_backend.state()->setTracks({
            Track{TrackType::Video, 1, {}, {}, QStringLiteral("hevc"), true, false},
            Track{TrackType::Audio, 1, {}, QStringLiteral("jpn"), QStringLiteral("aac"), true, false},
            Track{TrackType::Audio, 2, {}, QStringLiteral("spa"), QStringLiteral("aac"), false, false},
            Track{TrackType::Subtitle, 1, {}, QStringLiteral("spa"), QStringLiteral("ass"), true, false},
            Track{TrackType::Subtitle, 2, {}, QStringLiteral("eng"), QStringLiteral("ass"), false, false},
        });
        m_backend.seek(61.0, SeekMode::Absolute);
    }

    Q_INVOKABLE void unload() { m_backend.stop(); }
    Q_INVOKABLE void advance(double seconds) { m_backend.advance(seconds); }

    // Set OC_QML_SHOTS=<dir> to save component screenshots there.
    QString shotsDir() const { return qEnvironmentVariable("OC_QML_SHOTS"); }

    void expose(QQmlContext *context)
    {
        context->setContextProperty(QStringLiteral("fixture"), this);
        context->setContextProperty(QStringLiteral("testPlayer"), &m_player);
        context->setContextProperty(QStringLiteral("testShell"), &m_shell);
        context->setContextProperty(QStringLiteral("testActions"), &m_actionsVm);
        context->setContextProperty(QStringLiteral("testPlaylist"), &m_playlistVm);
    }

private:
    QTemporaryDir m_folder;
    FakePlayerBackend m_backend;
    Osd m_osd;
    ActionRegistry m_registry;
    PlaybackActions m_playback;
    ShellVm m_shell;
    Keymap m_keymap;
    PlayerVm m_player;
    ActionsVm m_actionsVm;
    FolderPlaylist m_playlist;
    PlaylistVm m_playlistVm;
};

class Setup : public QObject
{
    Q_OBJECT

public Q_SLOTS:
    void qmlEngineAvailable(QQmlEngine *engine)
    {
        m_fixture = std::make_unique<Fixture>();
        m_fixture->expose(engine->rootContext());
    }

private:
    std::unique_ptr<Fixture> m_fixture;
};

} // namespace oc

QUICK_TEST_MAIN_WITH_SETUP(tst_qml, oc::Setup)

#include "tst_qml.moc"
