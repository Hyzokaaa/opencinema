// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "action_registry.h"
#include "keymap_service.h"
#include "settings_schema.h"
#include "settings_store.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QSignalSpy>
#include <QTest>

#include <memory>

using namespace ol;

class TestKeymapService : public QObject
{
    Q_OBJECT

    std::unique_ptr<SettingsStore> m_settings;
    std::unique_ptr<KeymapService> m_service;
    std::unique_ptr<ActionRegistry> m_actions;

    std::optional<Binding> at(const char *input) const
    {
        return m_service->keymap()->lookup(*InputChord::parse(QString::fromLatin1(input)));
    }
    QJsonArray stored() const
    {
        return QJsonDocument::fromJson(m_settings->stringValue(settings::kKeyboardBindings).toUtf8()).array();
    }
    bool bind(const char *input, const char *action, QVariant arg = {})
    {
        QVariantMap m{{QStringLiteral("input"), QString::fromLatin1(input)}, {QStringLiteral("action"), QString::fromLatin1(action)}};
        if (arg.isValid())
            m.insert(QStringLiteral("arg"), arg);
        return m_actions->trigger(QStringLiteral("keymap.bind"), m).has_value();
    }

private Q_SLOTS:
    void init()
    {
        m_settings = std::make_unique<SettingsStore>();
        m_service = std::make_unique<KeymapService>(m_settings.get());
        m_actions = std::make_unique<ActionRegistry>();
        QVERIFY(m_service->registerInto(*m_actions));
    }

    void startsWithThePreset()
    {
        QCOMPARE(m_service->keymap()->bindings().size(), Keymap::defaults().bindings().size());
        QCOMPARE(at("F")->actionId, QStringLiteral("view.toggleFullscreen"));
        QVERIFY(stored().isEmpty());
        QVERIFY(!m_actions->info(QStringLiteral("keymap.resetAll"))->enabled);
    }

    void storesOnlyTheChanges()
    {
        const Keymap *keymap = m_service->keymap();
        QSignalSpy changed(m_service.get(), &KeymapService::changed);
        QVERIFY(bind("Ctrl+Right", "playback.seek", 10));
        QCOMPARE(at("Ctrl+Right")->arg.toDouble(), 10.0);
        QVERIFY(m_actions->trigger(QStringLiteral("keymap.unbind"), QStringLiteral("Q")));
        QVERIFY(!at("Q"));
        QCOMPARE(changed.count(), 2);
        QCOMPARE(m_service->keymap(), keymap); // the same object, for InputController

        const QJsonArray changes = stored();
        QCOMPARE(changes.size(), 2);
        QCOMPARE(changes[0].toObject().value(QStringLiteral("input")).toString(), QStringLiteral("Ctrl+Right"));
        QCOMPARE(changes[0].toObject().value(QStringLiteral("arg")).toDouble(), 10.0);
        QCOMPARE(changes[1].toObject().value(QStringLiteral("input")).toString(), QStringLiteral("Q"));
        QVERIFY(changes[1].toObject().value(QStringLiteral("action")).isNull());

        // Binding what the preset has again is no change.
        QVERIFY(bind("Q", "app.quit"));
        QCOMPARE(stored().size(), 1);
    }

    void takingAnInputFromAnotherCommand()
    {
        QVERIFY(bind("F", "view.toggleStats"));
        QCOMPARE(at("F")->actionId, QStringLiteral("view.toggleStats"));
        const Binding fullscreen{QStringLiteral("view.toggleFullscreen"), {}};
        QVERIFY(m_service->isChanged(fullscreen));
        QVERIFY(m_service->isChanged(Binding{QStringLiteral("view.toggleStats"), {}}));

        // Restoring fullscreen takes F back.
        QVERIFY(m_actions->trigger(QStringLiteral("keymap.reset"), QVariantMap{{QStringLiteral("action"), fullscreen.actionId}}));
        QCOMPARE(at("F")->actionId, QStringLiteral("view.toggleFullscreen"));
        QVERIFY(!m_service->isChanged(fullscreen));
        QVERIFY(stored().isEmpty());
    }

    void resetRestoresACommandWithItsArgument()
    {
        QVERIFY(m_actions->trigger(QStringLiteral("keymap.unbind"), QStringLiteral("Right")));
        QVERIFY(bind("L", "playback.seek", 5));
        const Binding forward{QStringLiteral("playback.seek"), 5.0};
        QVERIFY(m_service->isChanged(forward));
        QVERIFY(m_actions->trigger(QStringLiteral("keymap.reset"),
                                   QVariantMap{{QStringLiteral("action"), forward.actionId}, {QStringLiteral("arg"), 5}}));
        QCOMPARE(at("Right")->arg.toDouble(), 5.0);
        QVERIFY(!at("L")); // it had been the playlist's: that stays a change
        QVERIFY(!m_service->isChanged(forward));
        QVERIFY(m_service->isChanged(Binding{QStringLiteral("view.togglePlaylist"), {}}));
    }

    void changesStayOnTopOfAnotherPreset()
    {
        QVERIFY(bind("Ctrl+Right", "playback.seek", 10));
        QVERIFY(m_settings->set(settings::kKeyboardPreset, QStringLiteral("mpv")));
        QCOMPARE(at("Up")->actionId, QStringLiteral("playback.seek")); // mpv's
        QCOMPARE(at("Ctrl+Right")->arg.toDouble(), 10.0);              // still ours
        QVERIFY(m_actions->trigger(QStringLiteral("keymap.resetAll")));
        QVERIFY(!at("Ctrl+Right"));
        QCOMPARE(at("J")->actionId, QStringLiteral("tracks.cycleSubtitle"));
    }

    void readsWhatWasStored()
    {
        QVERIFY(m_settings->set(settings::kKeyboardBindings,
                                QStringLiteral(R"([{"input":"Alt+WheelUp","action":"playback.seek","arg":30},)"
                                               R"({"input":"Nonsense","action":"app.quit"},{"input":"M","action":null}])")));
        QCOMPARE(at("Alt+WheelUp")->arg.toDouble(), 30.0);
        QVERIFY(!at("M"));
        QVERIFY(at("Space")); // the rest is the preset
        QVERIFY(m_settings->set(settings::kKeyboardBindings, QStringLiteral("not json")));
        QCOMPARE(at("M")->actionId, QStringLiteral("audio.toggleMute"));
    }
};

QTEST_GUILESS_MAIN(TestKeymapService)
#include "tst_keymap_service.moc"
