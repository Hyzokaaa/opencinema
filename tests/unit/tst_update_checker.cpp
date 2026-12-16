// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "action_registry.h"
#include "fake_release_feed.h"
#include "fake_update_installer.h"
#include "osd.h"
#include "player_state.h"
#include "settings_store.h"
#include "update_checker.h"

#include <QSignalSpy>
#include <QTest>

#include <memory>

using namespace ol;

class TestUpdateChecker : public QObject
{
    Q_OBJECT

    FakeReleaseFeed m_feed;
    std::unique_ptr<SettingsStore> m_settings;
    Osd m_osd;
    PlayerState m_state;
    std::unique_ptr<ActionRegistry> m_actions;
    std::unique_ptr<UpdateChecker> m_checker;
    QStringList m_messages;

    void make(const QString &current)
    {
        m_actions = std::make_unique<ActionRegistry>();
        m_checker = std::make_unique<UpdateChecker>(&m_feed, m_settings.get(), &m_osd, &m_state, current);
        QVERIFY(m_checker->registerInto(*m_actions));
    }

    static QList<ReleaseInfo> published()
    {
        return {FakeReleaseFeed::release(QStringLiteral("v0.2.0-beta.1"), true),
                FakeReleaseFeed::release(QStringLiteral("v0.1.1")),
                FakeReleaseFeed::release(QStringLiteral("v0.1.0")),
                FakeReleaseFeed::release(QStringLiteral("v0.1.0-beta.2"), true)};
    }

private Q_SLOTS:
    void init()
    {
        m_feed = FakeReleaseFeed();
        m_feed.answer = published();
        m_settings = std::make_unique<SettingsStore>();
        m_messages.clear();
        m_state.resetMedia();
        m_state.setPaused(true);
        connect(&m_osd, &Osd::message, this, [this](const QString &t) { m_messages << t; });
    }

    void cleanup()
    {
        m_checker.reset();
        disconnect(&m_osd, nullptr, this, nullptr);
    }

    void betaUsersHearOfBetas()
    {
        make(QStringLiteral("0.1.0-beta.1"));
        m_checker->start(0);
        QTRY_COMPARE(m_checker->availableVersion(), QStringLiteral("0.2.0-beta.1"));
        QCOMPARE(m_checker->releasePage(),
                 QStringLiteral("https://github.com/Hyzokaaa/openlumiere/releases/tag/v0.2.0-beta.1"));
        QVERIFY(m_checker->promptVisible());
        QVERIFY(m_messages.isEmpty()); // the prompt says it
    }

    void promptWaitsWhileAVideoPlays()
    {
        m_state.setHasMedia(true);
        m_state.setPaused(false);
        make(QStringLiteral("0.1.0-beta.1"));
        QSignalSpy changed(m_checker.get(), &UpdateChecker::changed);
        m_checker->start(0);
        QTRY_VERIFY(!m_checker->availableVersion().isEmpty());
        QVERIFY(!m_checker->promptVisible());
        // Escape while playing is not for the hidden prompt.
        QVERIFY(!m_actions->info(QStringLiteral("updates.dismiss"))->enabled);
        changed.clear();
        m_state.setPaused(true);
        QVERIFY(!changed.isEmpty());
        QVERIFY(m_checker->promptVisible());
    }

    void notNowLeavesOnlyTheButton()
    {
        make(QStringLiteral("0.1.0-beta.1"));
        m_checker->start(0);
        QTRY_VERIFY(m_checker->promptVisible());
        QVERIFY(m_actions->trigger(QStringLiteral("updates.dismiss")));
        QVERIFY(!m_checker->promptVisible());
        QCOMPARE(m_checker->availableVersion(), QStringLiteral("0.2.0-beta.1"));
        // The next daily check does not bring it back.
        QVERIFY(m_actions->trigger(QStringLiteral("updates.check")));
        QTRY_VERIFY(m_checker->promptVisible()); // by hand it does
        QVERIFY(m_actions->trigger(QStringLiteral("updates.dismiss")));
        // The title bar button opens it again, even over a playing video.
        m_state.setHasMedia(true);
        m_state.setPaused(false);
        QVERIFY(m_actions->trigger(QStringLiteral("updates.show")));
        QVERIFY(m_checker->promptVisible());
    }

    void finalUsersOnlyHearOfFinals()
    {
        make(QStringLiteral("0.1.0"));
        m_checker->start(0);
        QTRY_COMPARE(m_checker->availableVersion(), QStringLiteral("0.1.1"));
    }

    void upToDateSaysNothingByItself()
    {
        make(QStringLiteral("0.2.0-beta.1"));
        m_checker->start(0);
        QTRY_COMPARE(m_feed.requests, 1);
        QTest::qWait(20);
        QVERIFY(m_checker->availableVersion().isEmpty());
        QVERIFY(m_messages.isEmpty());
        QVERIFY(!m_actions->info(QStringLiteral("updates.open"))->enabled);
    }

    void checkingByHandAlwaysAnswers()
    {
        make(QStringLiteral("0.2.0-beta.1"));
        QVERIFY(m_actions->trigger(QStringLiteral("updates.check")));
        QTRY_COMPARE(m_messages.size(), 2);
        QCOMPARE(m_messages.last(), QStringLiteral("OpenLumière is up to date"));

        m_feed.answer = fail(Error::Code::Unknown, QStringLiteral("offline"));
        QVERIFY(m_actions->trigger(QStringLiteral("updates.check")));
        QTRY_COMPARE(m_messages.size(), 4);
        QCOMPARE(m_messages.last(), QStringLiteral("Could not check for updates"));
    }

    void turnedOffMeansNoRequests()
    {
        QVERIFY(m_settings->set(settings::kCheckUpdates, false));
        make(QStringLiteral("0.1.0-beta.1"));
        m_checker->start(0);
        QTest::qWait(50);
        QCOMPARE(m_feed.requests, 0);
        // By hand it still works.
        QVERIFY(m_actions->trigger(QStringLiteral("updates.check")));
        QTRY_COMPARE(m_checker->availableVersion(), QStringLiteral("0.2.0-beta.1"));
    }

    void turningItOffHidesTheNotice()
    {
        make(QStringLiteral("0.1.0-beta.1"));
        m_checker->start(0);
        QTRY_VERIFY(!m_checker->availableVersion().isEmpty());
        QVERIFY(m_settings->set(settings::kCheckUpdates, false));
        QVERIFY(m_checker->availableVersion().isEmpty());
    }

    void skippedVersionIsNotAnnouncedAgain()
    {
        make(QStringLiteral("0.1.0-beta.1"));
        m_checker->start(0);
        QTRY_VERIFY(!m_checker->availableVersion().isEmpty());
        QVERIFY(m_actions->trigger(QStringLiteral("updates.skip")));
        QCOMPARE(m_settings->stringValue(settings::kSkippedUpdate), QStringLiteral("0.2.0-beta.1"));
        QVERIFY(m_checker->availableVersion().isEmpty());

        // Next start: silent.
        m_messages.clear();
        make(QStringLiteral("0.1.0-beta.1"));
        m_checker->start(0);
        QTRY_COMPARE(m_feed.requests, 2);
        QTest::qWait(20);
        QVERIFY(m_checker->availableVersion().isEmpty());
        QVERIFY(m_messages.isEmpty());

        // A still newer one is announced.
        m_feed.answer->prepend(FakeReleaseFeed::release(QStringLiteral("v0.2.0-beta.2"), true));
        QVERIFY(m_actions->trigger(QStringLiteral("updates.check")));
        QTRY_COMPARE(m_checker->availableVersion(), QStringLiteral("0.2.0-beta.2"));
    }

    void openAsksForTheReleasePage()
    {
        make(QStringLiteral("0.1.0-beta.1"));
        QSignalSpy open(m_checker.get(), &UpdateChecker::openPageRequested);
        m_checker->start(0);
        QTRY_VERIFY(!m_checker->availableVersion().isEmpty());
        QVERIFY(m_actions->trigger(QStringLiteral("updates.open")));
        QCOMPARE(open.size(), 1);
        QVERIFY(!m_checker->promptVisible());
        QCOMPARE(open.first().first().toString(), m_checker->releasePage());
    }

    void ignoresDraftsAndForeignPages()
    {
        const AppVersion current = *AppVersion::parse(u"0.1.0-beta.1");
        QList<ReleaseInfo> releases{
            {QStringLiteral("v9.0.0"), QStringLiteral("https://github.com/Hyzokaaa/openlumiere/releases/tag/v9.0.0"), false, true},
            {QStringLiteral("v8.0.0"), QStringLiteral("https://example.com/releases/v8.0.0"), false, false},
            {QStringLiteral("v8.0.0"), QStringLiteral("http://github.com/Hyzokaaa/openlumiere/releases/tag/v8.0.0"), false, false},
            {QStringLiteral("nightly"), QStringLiteral("https://github.com/Hyzokaaa/openlumiere/releases/tag/nightly"), false, false},
        };
        QVERIFY(!UpdateChecker::newest(releases, current));
        // Numbered as a beta but not flagged as one: still a beta.
        releases.append(FakeReleaseFeed::release(QStringLiteral("v0.3.0-beta.1")));
        QVERIFY(!UpdateChecker::newest(releases, *AppVersion::parse(u"0.1.0")));
        QCOMPARE(UpdateChecker::newest(releases, current)->version.toString(), QStringLiteral("0.3.0-beta.1"));
    }

    void installsWhereItCan()
    {
        FakeUpdateInstaller installer;
        m_feed.answer = QList<ReleaseInfo>{FakeReleaseFeed::withFiles(QStringLiteral("v0.2.0-beta.1"), true)};
        m_actions = std::make_unique<ActionRegistry>();
        m_checker = std::make_unique<UpdateChecker>(&m_feed, m_settings.get(), &m_osd, &m_state,
                                                    QStringLiteral("0.1.0-beta.1"), &installer);
        QVERIFY(m_checker->registerInto(*m_actions));
        QSignalSpy quit(m_checker.get(), &UpdateChecker::quitRequested);
        m_checker->start(0);
        QTRY_VERIFY(m_checker->canInstall());

        QVERIFY(m_actions->trigger(QStringLiteral("updates.install")));
        QCOMPARE(m_checker->installStep(), UpdateChecker::InstallStep::Downloading);
        QVERIFY(!m_actions->info(QStringLiteral("updates.install"))->enabled); // once at a time
        const QString base = QStringLiteral("https://github.com/Hyzokaaa/openlumiere/releases/download/v0.2.0-beta.1/");
        QCOMPARE(installer.asked, (QList<QUrl>{QUrl(base + QStringLiteral("OpenLumiere-0.2.0-beta.1-windows-x64-setup.exe")),
                                              QUrl(base + QStringLiteral("SHA256SUMS"))}));
        installer.report(0.5);
        QCOMPARE(m_checker->installProgress(), 0.5);

        installer.finish({});
        QTRY_COMPARE(quit.size(), 1);
    }

    void flatpakUpdatesWithoutReleaseFiles()
    {
        // A Flatpak updates from its repository: the release only says that
        // a newer version is out.
        FakeUpdateInstaller flatpak;
        flatpak.suffix.clear();
        flatpak.fromRepository = true;
        m_feed.answer = QList<ReleaseInfo>{FakeReleaseFeed::release(QStringLiteral("v0.2.0-beta.1"), true)};
        m_actions = std::make_unique<ActionRegistry>();
        m_checker = std::make_unique<UpdateChecker>(&m_feed, m_settings.get(), &m_osd, &m_state,
                                                    QStringLiteral("0.1.0-beta.1"), &flatpak);
        QVERIFY(m_checker->registerInto(*m_actions));
        QSignalSpy quit(m_checker.get(), &UpdateChecker::quitRequested);
        m_checker->start(0);
        QTRY_VERIFY(m_checker->canInstall());
        QVERIFY(m_actions->trigger(QStringLiteral("updates.install")));
        QCOMPARE(flatpak.asked, (QList<QUrl>{QUrl(), QUrl()}));
        flatpak.finish({});
        QTRY_COMPARE(quit.size(), 1);
    }

    void failedInstallLeavesTheDownloadPage()
    {
        FakeUpdateInstaller installer;
        m_feed.answer = QList<ReleaseInfo>{FakeReleaseFeed::withFiles(QStringLiteral("v0.2.0-beta.1"), true)};
        m_actions = std::make_unique<ActionRegistry>();
        m_checker = std::make_unique<UpdateChecker>(&m_feed, m_settings.get(), &m_osd, &m_state,
                                                    QStringLiteral("0.1.0-beta.1"), &installer);
        QVERIFY(m_checker->registerInto(*m_actions));
        QSignalSpy quit(m_checker.get(), &UpdateChecker::quitRequested);
        m_checker->start(0);
        QTRY_VERIFY(m_checker->canInstall());
        QVERIFY(m_actions->trigger(QStringLiteral("updates.install")));
        installer.finish(fail(Error::Code::InvalidArgument, QStringLiteral("checksum mismatch")));
        QTRY_COMPARE(m_checker->installStep(), UpdateChecker::InstallStep::Failed);
        QCOMPARE(quit.size(), 0);
        QCOMPARE(m_messages.last(), QStringLiteral("The update could not be installed"));
        QVERIFY(m_actions->info(QStringLiteral("updates.open"))->enabled); // by hand, then
        QVERIFY(m_actions->info(QStringLiteral("updates.install"))->enabled); // or try again
    }

    void noInstallWithoutTheFiles()
    {
        // Portable copy or another system: nothing it can install.
        FakeUpdateInstaller portable;
        portable.suffix.clear();
        m_feed.answer = QList<ReleaseInfo>{FakeReleaseFeed::withFiles(QStringLiteral("v0.2.0-beta.1"), true)};
        m_actions = std::make_unique<ActionRegistry>();
        m_checker = std::make_unique<UpdateChecker>(&m_feed, m_settings.get(), &m_osd, &m_state,
                                                    QStringLiteral("0.1.0-beta.1"), &portable);
        QVERIFY(m_checker->registerInto(*m_actions));
        m_checker->start(0);
        QTRY_VERIFY(!m_checker->availableVersion().isEmpty());
        QVERIFY(!m_checker->canInstall());
        QVERIFY(!m_actions->info(QStringLiteral("updates.install"))->enabled);

        // A release without the installer, or with files from elsewhere.
        ReleaseInfo odd = FakeReleaseFeed::release(QStringLiteral("v0.3.0-beta.1"), true);
        odd.assets = {{QStringLiteral("OpenLumiere-0.3.0-beta.1-windows-x64-setup.exe"),
                       QStringLiteral("https://example.com/OpenLumiere-0.3.0-beta.1-windows-x64-setup.exe")},
                      {QStringLiteral("SHA256SUMS"), QStringLiteral("https://example.com/SHA256SUMS")}};
        const auto pick = UpdateChecker::newest({odd}, *AppVersion::parse(u"0.1.0-beta.1"),
                                                QStringLiteral("-windows-x64-setup.exe"));
        QVERIFY(pick && pick->package.isEmpty() && pick->checksums.isEmpty());
    }

    void unreadableOwnVersionNeverChecks()
    {
        make(QStringLiteral("dev"));
        m_checker->start(0);
        QTest::qWait(50);
        QCOMPARE(m_feed.requests, 0);
        QVERIFY(!m_actions->info(QStringLiteral("updates.check"))->enabled);
    }
};

QTEST_GUILESS_MAIN(TestUpdateChecker)
#include "tst_update_checker.moc"
