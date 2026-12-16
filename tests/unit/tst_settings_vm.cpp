// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "action_registry.h"
#include "settings_schema.h"
#include "settings_store.h"
#include "settings_vm.h"

#include <QSignalSpy>
#include <QTest>

using namespace ol;

namespace {

QStringList keys(const QVariantList &items)
{
    QStringList out;
    for (const QVariant &v : items)
        out << v.toMap().value(QStringLiteral("key")).toString();
    return out;
}

} // namespace

class TestSettingsVm : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void foldIgnoresCaseAndAccents()
    {
        QCOMPARE(SettingsVm::fold(QStringLiteral("Español BATERÍA")), QStringLiteral("espanol bateria"));
    }

    void categoriesHideTheInternalOnes()
    {
        SettingsStore store;
        SettingsVm vm(&store, SettingsSchema::standard(), QStringLiteral(QM_DIR));
        QStringList ids;
        for (const QVariant &c : vm.categories())
            ids << c.toMap().value(QStringLiteral("id")).toString();
        QVERIFY(ids.contains(QStringLiteral("interface")));
        QVERIFY(!ids.contains(QStringLiteral("audio"))); // only the remembered volume lives there
    }

    void categoryListsItsSettings()
    {
        SettingsStore store;
        SettingsVm vm(&store, SettingsSchema::standard(), QStringLiteral(QM_DIR));
        QCOMPARE(keys(vm.settings({}, QStringLiteral("interface"))), (QStringList{settings::kUiLanguage, settings::kStayOnTop, settings::kWindowFrame, settings::kSingleWindow}));
        QVERIFY(!keys(vm.settings({}, {})).contains(settings::kVolume));
    }

    // The interface here is English (no translator installed), yet a search
    // in Spanish finds the setting: every shipped language is searched.
    void searchWorksInEveryLanguage_data()
    {
        QTest::addColumn<QString>("query");
        QTest::addColumn<QString>("key");
        QTest::newRow("english") << "language" << settings::kUiLanguage;
        QTest::newRow("spanish") << "idioma interfaz" << settings::kUiLanguage;
        QTest::newRow("synonym") << "LENGUAJE" << settings::kUiLanguage;
        QTest::newRow("choice name") << "español" << settings::kUiLanguage;
        QTest::newRow("no accents") << "bateria" << settings::kHwdec;
        QTest::newRow("category") << "reproduccion" << settings::kResume;
        QTest::newRow("keyword") << "seguir viendo" << settings::kResume;
    }

    void searchWorksInEveryLanguage()
    {
        QFETCH(QString, query);
        QFETCH(QString, key);
        SettingsStore store;
        SettingsVm vm(&store, SettingsSchema::standard(), QStringLiteral(QM_DIR));
        QVERIFY2(keys(vm.settings(query, QStringLiteral("video"))).contains(key), qPrintable(query));
    }

    void searchWithNoMatch()
    {
        SettingsStore store;
        SettingsVm vm(&store, SettingsSchema::standard(), QStringLiteral(QM_DIR));
        QVERIFY(vm.settings(QStringLiteral("xyzzy"), {}).isEmpty());
    }

    void describesChoicesAndValues()
    {
        SettingsStore store;
        SettingsVm vm(&store, SettingsSchema::standard(), QStringLiteral(QM_DIR));
        const QVariantMap language = vm.settings({}, QStringLiteral("interface")).first().toMap();
        QCOMPARE(language.value(QStringLiteral("kind")).toString(), QStringLiteral("choice"));
        QVERIFY(!language.value(QStringLiteral("restartRequired")).toBool()); // applies live
        const QVariantList choices = language.value(QStringLiteral("choices")).toList();
        QCOMPARE(choices.size(), 4);
        QCOMPARE(choices[2].toMap().value(QStringLiteral("value")).toString(), QStringLiteral("en_GB"));
        QCOMPARE(choices[2].toMap().value(QStringLiteral("title")).toString(), QStringLiteral("English (UK)"));
        QCOMPARE(choices[3].toMap().value(QStringLiteral("title")).toString(), QStringLiteral("Español"));
    }

    void findsBritishSpellings()
    {
        // The British English keywords are searched too.
        SettingsStore store;
        SettingsVm vm(&store, SettingsSchema::standard(), QStringLiteral(QM_DIR));
        const QVariantList found = vm.settings(QStringLiteral("minimise"), {});
        QCOMPARE(found.size(), 1);
        QCOMPARE(found.first().toMap().value(QStringLiteral("key")).toString(), settings::kWindowFrame);
    }

    void changesGoThroughTheActionAndRefresh()
    {
        SettingsStore store;
        ActionRegistry registry;
        QVERIFY(store.registerInto(registry));
        SettingsVm vm(&store, SettingsSchema::standard(), QStringLiteral(QM_DIR));
        QSignalSpy changed(&vm, &SettingsVm::changed);
        QVERIFY(registry.trigger(QStringLiteral("settings.set"),
                                 QVariantMap{{QStringLiteral("key"), settings::kUiLanguage},
                                             {QStringLiteral("value"), QStringLiteral("es")}}));
        QCOMPARE(store.stringValue(settings::kUiLanguage), QStringLiteral("es"));
        QCOMPARE(changed.count(), 1);
        QCOMPARE(vm.revision(), 1);
        // Invalid values are refused by the store.
        registry.trigger(QStringLiteral("settings.set"), QVariantMap{{QStringLiteral("key"), settings::kUiLanguage},
                                                                     {QStringLiteral("value"), QStringLiteral("xx")}});
        QCOMPARE(store.stringValue(settings::kUiLanguage), QStringLiteral("es"));
    }
};

QTEST_GUILESS_MAIN(TestSettingsVm)
#include "tst_settings_vm.moc"
