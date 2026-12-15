// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "fake_player_backend.h"
#include "player_preferences.h"
#include "player_state.h"
#include "languages.h"
#include "settings_file.h"
#include "settings_schema.h"
#include "settings_store.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace oc;

namespace {

QByteArray readFile(const QString &path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

void writeFile(const QString &path, const QByteArray &data)
{
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(data);
}

} // namespace

class TestSettings : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void defaults()
    {
        SettingsStore store;
        QCOMPARE(store.doubleValue(settings::kVolume), 100.0);
        QCOMPARE(store.stringValue(settings::kHwdec), QStringLiteral("auto-safe"));
        QVERIFY(store.boolValue(settings::kResume));
    }

    void validationRejectsWithoutClamping()
    {
        SettingsStore store;
        QCOMPARE(store.set(settings::kVolume, 500.0).error().code, Error::Code::InvalidArgument);
        QCOMPARE(store.set(settings::kHwdec, QStringLiteral("cuda-magic")).error().code, Error::Code::InvalidArgument);
        QCOMPARE(store.set(settings::kResume, QStringLiteral("yes")).error().code, Error::Code::InvalidArgument);
        QCOMPARE(store.set(QStringLiteral("no.such.key"), 1).error().code, Error::Code::NotFound);
        QCOMPARE(store.doubleValue(settings::kVolume), 100.0);
        // Integers are fine for doubles.
        QVERIFY(store.set(settings::kVolume, 40));
        QCOMPARE(store.doubleValue(settings::kVolume), 40.0);
    }

    void changedOnlyOnRealChanges()
    {
        SettingsStore store;
        QSignalSpy changed(&store, &SettingsStore::changed);
        QVERIFY(store.set(settings::kVolume, 100.0));
        QCOMPARE(changed.count(), 0);
        QVERIFY(store.set(settings::kVolume, 80.0));
        QCOMPARE(changed.count(), 1);
        QCOMPARE(changed.first().at(0).toString(), settings::kVolume);
    }

    void jsonRoundTrip()
    {
        SettingsStore a;
        QVERIFY(a.set(settings::kVolume, 55.0));
        QVERIFY(a.set(settings::kSubtitleLanguages, QStringLiteral("spa,eng")));
        QVERIFY(a.set(settings::kResume, false));

        SettingsStore b;
        const auto warnings = b.loadJson(a.toJson());
        QVERIFY(warnings);
        QVERIFY(warnings->isEmpty());
        QCOMPARE(b.toJson(), a.toJson());
        QCOMPARE(QJsonDocument::fromJson(a.toJson()).object().value(QStringLiteral("schemaVersion")).toInt(),
                 SettingsSchema::kVersion);
    }

    void badValuesFallBackWithWarnings()
    {
        SettingsStore store;
        const auto warnings = store.loadJson(R"({"schemaVersion":1,"settings":{
            "audio.volume": 999, "video.hwdec": "no", "old.key": 1, "playback.resume": "nope"}})");
        QVERIFY(warnings);
        QCOMPARE(warnings->size(), 3);
        QCOMPARE(store.doubleValue(settings::kVolume), 100.0);
        QCOMPARE(store.stringValue(settings::kHwdec), QStringLiteral("no"));
        QVERIFY(store.boolValue(settings::kResume));
    }

    void newerOrBrokenFilesAreRefused()
    {
        SettingsStore store;
        QCOMPARE(store.loadJson("not json").error().code, Error::Code::InvalidArgument);
        QCOMPARE(store.loadJson(R"({"schemaVersion":99,"settings":{"audio.volume":10}})").error().code,
                 Error::Code::Unsupported);
        QCOMPARE(store.doubleValue(settings::kVolume), 100.0);
    }

    void fileSavesChangesAfterADelay()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("sub/settings.json"));
        SettingsStore store;
        {
            SettingsFile file(&store, path);
            file.load(); // missing: defaults
            QVERIFY(store.set(settings::kVolume, 70.0));
            QVERIFY(store.set(settings::kVolume, 65.0));
            QTRY_VERIFY(QFile::exists(path));
        }
        SettingsStore reloaded;
        SettingsFile file(&reloaded, path);
        file.load();
        QCOMPARE(reloaded.doubleValue(settings::kVolume), 65.0);
    }

    void destructionFlushesPendingChanges()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("settings.json"));
        SettingsStore store;
        {
            SettingsFile file(&store, path);
            QVERIFY(store.set(settings::kResume, false));
        }
        QVERIFY(readFile(path).contains("\"playback.resume\": false"));
    }

    void loadingDoesNotRewriteTheFile()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("settings.json"));
        const QByteArray original = R"({"schemaVersion":1,"settings":{"audio.volume":30}})";
        writeFile(path, original);
        SettingsStore store;
        {
            SettingsFile file(&store, path);
            file.load();
            QCOMPARE(store.doubleValue(settings::kVolume), 30.0);
        }
        QCOMPARE(readFile(path), original);
    }

    void volumeIsRestoredAndRemembered()
    {
        SettingsStore store;
        QVERIFY(store.set(settings::kVolume, 35.0));
        FakePlayerBackend backend;
        PlayerPreferences prefs(&store, &backend);
        QCOMPARE(backend.state()->volume(), 35.0);
        backend.setVolume(80.0);
        QCOMPARE(store.doubleValue(settings::kVolume), 80.0);
    }

    void subtitleLanguagesFollowTheInterface()
    {
        SettingsStore store;
        QVERIFY(store.set(settings::kUiLanguage, QStringLiteral("es")));
        QCOMPARE(subtitleLanguages(store), QStringList{QStringLiteral("spa")});
        QVERIFY(store.set(settings::kSubtitleLanguages, QStringLiteral("en, ja")));
        QCOMPARE(subtitleLanguages(store), (QStringList{QStringLiteral("eng"), QStringLiteral("jpn")}));
        QCOMPARE(trackLanguageTags({QStringLiteral("spa"), QStringLiteral("fra")}),
                 (QStringList{QStringLiteral("spa"), QStringLiteral("es"), QStringLiteral("fra"), QStringLiteral("fr"),
                              QStringLiteral("fre")}));
    }

    void preferredSubtitlesReachThePlayerLive()
    {
        SettingsStore store;
        QVERIFY(store.set(settings::kUiLanguage, QStringLiteral("en")));
        FakePlayerBackend backend;
        PlayerPreferences prefs(&store, &backend);
        QCOMPARE(backend.preferredSubtitleLanguages(), (QStringList{QStringLiteral("eng"), QStringLiteral("en")}));
        QVERIFY(store.set(settings::kUiLanguage, QStringLiteral("es")));
        QCOMPARE(backend.preferredSubtitleLanguages(), (QStringList{QStringLiteral("spa"), QStringLiteral("es")}));
    }

    void newerFileIsNeverOverwritten()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("settings.json"));
        const QByteArray newer = R"({"schemaVersion":99,"settings":{}})";
        writeFile(path, newer);
        SettingsStore store;
        {
            SettingsFile file(&store, path);
            file.load();
            QVERIFY(file.isReadOnly());
            QVERIFY(store.set(settings::kVolume, 10.0));
        }
        QCOMPARE(readFile(path), newer);
    }
};

QTEST_GUILESS_MAIN(TestSettings)
#include "tst_settings.moc"
