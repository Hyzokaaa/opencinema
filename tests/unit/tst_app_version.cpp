// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app_version.h"
#include "i_release_feed.h"

#include <QTest>

using namespace ol;

class TestAppVersion : public QObject
{
    Q_OBJECT

    static AppVersion v(const char *text) { return *AppVersion::parse(QString::fromLatin1(text)); }

private Q_SLOTS:
    void parses()
    {
        const auto a = AppVersion::parse(u"v0.1.0-beta.2");
        QVERIFY(a);
        QCOMPARE(a->major, 0);
        QCOMPARE(a->minor, 1);
        QCOMPARE(a->patch, 0);
        QCOMPARE(a->prerelease, (QStringList{QStringLiteral("beta"), QStringLiteral("2")}));
        QCOMPARE(a->toString(), QStringLiteral("0.1.0-beta.2"));
        QCOMPARE(v("1.2.3+build.7").toString(), QStringLiteral("1.2.3"));
    }

    void rejectsWhatIsNotAVersion_data()
    {
        QTest::addColumn<QString>("text");
        for (const char *t : {"", "1.2", "1.2.3.4", "01.2.3", "1.2.3-", "1.2.3-beta..1", "1.2.3-beta.01", "latest", "v"})
            QTest::newRow(t) << QString::fromLatin1(t);
    }
    void rejectsWhatIsNotAVersion()
    {
        QFETCH(QString, text);
        QVERIFY(!AppVersion::parse(text));
    }

    void ordersLikeSemanticVersioning()
    {
        const QList<AppVersion> ascending{v("0.1.0-alpha"), v("0.1.0-beta"), v("0.1.0-beta.2"), v("0.1.0-beta.10"),
                                          v("0.1.0-beta.10.1"), v("0.1.0-rc.1"), v("0.1.0"), v("0.1.1"),
                                          v("0.2.0"), v("1.0.0")};
        for (qsizetype i = 1; i < ascending.size(); ++i) {
            QVERIFY2(ascending[i - 1] < ascending[i], qPrintable(ascending[i - 1].toString() + " < " + ascending[i].toString()));
            QVERIFY(ascending[i] > ascending[i - 1]);
        }
        QVERIFY(v("v1.0.0") == v("1.0.0"));
    }

    void readsGitHubReleases()
    {
        const QByteArray json =
            "[{\"tag_name\": \"v0.1.0-beta.2\","
            "  \"html_url\": \"https://github.com/Hyzokaaa/openlumiere/releases/tag/v0.1.0-beta.2\","
            "  \"prerelease\": true, \"draft\": false, \"assets\": []},"
            " {\"tag_name\": \"\", \"html_url\": \"x\"},"
            " {\"tag_name\": \"v0.0.9\", \"html_url\": \"https://github.com/Hyzokaaa/openlumiere/releases/tag/v0.0.9\"}]";
        const auto releases = parseGitHubReleases(json);
        QVERIFY(releases);
        QCOMPARE(releases->size(), 2);
        QCOMPARE(releases->at(0).tag, QStringLiteral("v0.1.0-beta.2"));
        QVERIFY(releases->at(0).prerelease);
        QVERIFY(!releases->at(1).prerelease);
        QVERIFY(!parseGitHubReleases("{\"message\": \"rate limited\"}"));
        QVERIFY(!parseGitHubReleases("<html>"));
    }
};

QTEST_GUILESS_MAIN(TestAppVersion)
#include "tst_app_version.moc"
