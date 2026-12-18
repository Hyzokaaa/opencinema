// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "keymap_service.h"

#include "action_registry.h"
#include "settings_schema.h"
#include "settings_store.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLoggingCategory>
#include <QSet>

Q_LOGGING_CATEGORY(lcKeymap, "ol.keymap")

namespace ol {

namespace {

QSet<QString> chordTexts(const Keymap &m)
{
    QSet<QString> out;
    for (const auto &[chord, binding] : m.bindings())
        out.insert(chord.toString());
    return out;
}

} // namespace

KeymapService::KeymapService(SettingsStore *settings, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
{
    rebuild();
    connect(m_settings, &SettingsStore::changed, this, [this](const QString &key) {
        if (key == settings::kKeyboardPreset || key == settings::kKeyboardBindings)
            rebuild();
    });
}

void KeymapService::rebuild()
{
    m_preset = Keymap::preset(m_settings->stringValue(settings::kKeyboardPreset));
    m_keymap = m_preset;
    const QByteArray stored = m_settings->stringValue(settings::kKeyboardBindings).toUtf8();
    if (!stored.isEmpty()) {
        const QJsonArray changes = QJsonDocument::fromJson(stored).array();
        for (const QJsonValue &v : changes) {
            const QJsonObject o = v.toObject();
            const auto chord = InputChord::parse(o.value(QStringLiteral("input")).toString());
            if (!chord) {
                qCWarning(lcKeymap).noquote() << "ignoring unknown input" << o.value(QStringLiteral("input")).toString();
                continue;
            }
            const QString action = o.value(QStringLiteral("action")).toString();
            if (action.isEmpty())
                m_keymap.unbind(*chord);
            else
                m_keymap.bind(*chord, commandFrom(o.toVariantMap()));
        }
    }
    Q_EMIT changed();
}

void KeymapService::store(const Keymap &keymap)
{
    // What differs from the preset, in a stable order.
    QSet<QString> inputs = chordTexts(m_preset) | chordTexts(keymap);
    QStringList sorted(inputs.begin(), inputs.end());
    sorted.sort();
    QJsonArray changes;
    for (const QString &text : std::as_const(sorted)) {
        const auto chord = InputChord::parse(text);
        if (!chord)
            continue;
        const auto now = keymap.lookup(*chord);
        if (now == m_preset.lookup(*chord))
            continue;
        QJsonObject o{{QStringLiteral("input"), text}, {QStringLiteral("action"), now ? QJsonValue(now->actionId) : QJsonValue()}};
        if (now && now->arg.isValid())
            o.insert(QStringLiteral("arg"), now->arg.toDouble());
        changes.append(o);
    }
    const QString json = changes.isEmpty() ? QString() : QString::fromUtf8(QJsonDocument(changes).toJson(QJsonDocument::Compact));
    (void)m_settings->set(settings::kKeyboardBindings, json);
}

Binding KeymapService::commandFrom(const QVariant &arg)
{
    const QVariantMap map = arg.toMap();
    const QVariant value = map.value(QStringLiteral("arg"));
    return {map.value(QStringLiteral("action")).toString(), value.isValid() && !value.isNull() ? QVariant(value.toDouble()) : QVariant()};
}

bool KeymapService::isChanged(const Binding &command) const
{
    const auto inputs = [&](const Keymap &m) {
        QStringList out;
        for (const auto &[chord, binding] : m.bindingsFor(command))
            out << chord.toString();
        out.sort();
        return out;
    };
    return inputs(m_keymap) != inputs(m_preset);
}

Result<void> KeymapService::registerInto(ActionRegistry &registry)
{
    const auto edit = [this](auto change) {
        Keymap next = m_keymap;
        change(next);
        store(next);
    };
    const QList<Action> actions{
        {QStringLiteral("keymap.bind"), QStringLiteral(QT_TR_NOOP("Change a shortcut")),
         [this, edit](const QVariant &arg) {
             const auto chord = InputChord::parse(arg.toMap().value(QStringLiteral("input")).toString());
             const Binding command = commandFrom(arg);
             if (chord && !command.actionId.isEmpty())
                 edit([&](Keymap &m) { m.bind(*chord, command); });
         },
         {}},
        {QStringLiteral("keymap.unbind"), QStringLiteral(QT_TR_NOOP("Remove a shortcut")),
         [this, edit](const QVariant &arg) {
             if (const auto chord = InputChord::parse(arg.toString()))
                 edit([&](Keymap &m) { m.unbind(*chord); });
         },
         {}},
        {QStringLiteral("keymap.reset"), QStringLiteral(QT_TR_NOOP("Restore a shortcut")),
         [this, edit](const QVariant &arg) {
             const Binding command = commandFrom(arg);
             edit([&](Keymap &m) {
                 for (const auto &[chord, binding] : m.bindingsFor(command))
                     m.unbind(chord);
                 for (const auto &[chord, binding] : m_preset.bindingsFor(command))
                     m.bind(chord, binding);
             });
         },
         {}},
        {QStringLiteral("keymap.resetAll"), QStringLiteral(QT_TR_NOOP("Restore all shortcuts")),
         [this](const QVariant &) { (void)m_settings->set(settings::kKeyboardBindings, QString()); },
         [this] { return !m_settings->stringValue(settings::kKeyboardBindings).isEmpty(); }},
    };
    for (Action a : actions) {
        a.context = staticMetaObject.className();
        if (auto r = registry.add(a); !r)
            return r;
    }
    return {};
}

} // namespace ol
