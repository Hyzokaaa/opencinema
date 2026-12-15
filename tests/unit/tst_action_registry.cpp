// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "action_registry.h"

#include <QSignalSpy>
#include <QTest>
#include <QTranslator>

using namespace ol;

class TestActionRegistry : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void titlesWithAContextAreTranslatedWhenRead()
    {
        // A translator that turns "Quit" into "Salir" in context "Ctx".
        class Fake : public QTranslator
        {
        public:
            QString translate(const char *context, const char *source, const char *, int) const override
            {
                return QByteArray(context) == "Ctx" && QByteArray(source) == "Quit" ? QStringLiteral("Salir") : QString();
            }
            bool isEmpty() const override { return false; }
        } fake;
        ActionRegistry registry;
        QVERIFY(registry.add({QStringLiteral("app.quit"), QStringLiteral("Quit"), [](const QVariant &) {}, {}, "Ctx"}));
        QCOMPARE(registry.info(QStringLiteral("app.quit"))->title, QStringLiteral("Quit"));
        QCoreApplication::installTranslator(&fake);
        QCOMPARE(registry.info(QStringLiteral("app.quit"))->title, QStringLiteral("Salir")); // no re-registration
        QCoreApplication::removeTranslator(&fake);
    }

    void triggersWithArgument()
    {
        ActionRegistry registry;
        QVariant received;
        QVERIFY(registry.add({QStringLiteral("a.b"), QStringLiteral("A"), [&](const QVariant &arg) { received = arg; }, {}}));
        QSignalSpy spy(&registry, &ActionRegistry::triggered);

        QVERIFY(registry.trigger(QStringLiteral("a.b"), 42));

        QCOMPARE(received.toInt(), 42);
        QCOMPARE(spy.count(), 1);
    }

    void rejectsInvalidRegistrations()
    {
        ActionRegistry registry;
        const auto noop = [](const QVariant &) {};
        QVERIFY(registry.add({QStringLiteral("x"), {}, noop, {}}));

        const auto duplicate = registry.add({QStringLiteral("x"), {}, noop, {}});
        QVERIFY(!duplicate);
        QCOMPARE(duplicate.error().code, Error::Code::InvalidArgument);
        QVERIFY(!registry.add({QString(), {}, noop, {}}));
        QVERIFY(!registry.add({QStringLiteral("y"), {}, {}, {}}));
    }

    void unknownActionIsNotFound()
    {
        ActionRegistry registry;
        const auto r = registry.trigger(QStringLiteral("nope"));
        QVERIFY(!r);
        QCOMPARE(r.error().code, Error::Code::NotFound);
        QVERIFY(!registry.info(QStringLiteral("nope")).has_value());
    }

    void disabledActionDoesNotRun()
    {
        ActionRegistry registry;
        bool enabled = false;
        int runs = 0;
        QVERIFY(registry.add({QStringLiteral("x"), {}, [&](const QVariant &) { ++runs; }, [&] { return enabled; }}));

        const auto r = registry.trigger(QStringLiteral("x"));
        QCOMPARE(r.error().code, Error::Code::Unsupported);
        QCOMPARE(runs, 0);
        QVERIFY(!registry.info(QStringLiteral("x"))->enabled);

        enabled = true;
        QVERIFY(registry.trigger(QStringLiteral("x")));
        QCOMPARE(runs, 1);
    }

    void listsInRegistrationOrder()
    {
        ActionRegistry registry;
        const auto noop = [](const QVariant &) {};
        QVERIFY(registry.add({QStringLiteral("b"), QStringLiteral("B"), noop, {}}));
        QVERIFY(registry.add({QStringLiteral("a"), QStringLiteral("A"), noop, {}}));

        const auto all = registry.list();
        QCOMPARE(all.size(), 2);
        QCOMPARE(all[0].id, QStringLiteral("b"));
        QCOMPARE(all[1].title, QStringLiteral("A"));
    }
};

QTEST_GUILESS_MAIN(TestActionRegistry)
#include "tst_action_registry.moc"
