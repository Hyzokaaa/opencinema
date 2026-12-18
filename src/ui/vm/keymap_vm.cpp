// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "keymap_vm.h"

#include "action_registry.h"
#include "input_controller.h"
#include "key_commands.h"
#include "keymap_service.h"

#include <QCoreApplication>
#include <QKeySequence>

namespace ol {

QString chordText(const InputChord &chord)
{
    if (chord.kind == InputChord::Kind::Key)
        return QKeySequence(QKeyCombination(chord.modifiers, Qt::Key(chord.key))).toString(QKeySequence::NativeText);
    // The platform's modifier names, as in "Ctrl+A" without the "A".
    QString mods;
    if (chord.modifiers != Qt::NoModifier) {
        mods = QKeySequence(QKeyCombination(chord.modifiers, Qt::Key_A)).toString(QKeySequence::NativeText);
        mods.chop(1);
    }
    switch (chord.kind) {
    case InputChord::Kind::WheelUp:
        return mods + QCoreApplication::translate("KeymapVm", "Wheel up");
    case InputChord::Kind::WheelDown:
        return mods + QCoreApplication::translate("KeymapVm", "Wheel down");
    case InputChord::Kind::DoubleClick:
        return mods + QCoreApplication::translate("KeymapVm", "Double click");
    case InputChord::Kind::MiddleClick:
        return mods + QCoreApplication::translate("KeymapVm", "Middle click");
    case InputChord::Kind::Key:
        break;
    }
    return {};
}

KeymapVm::KeymapVm(KeymapService *service, ActionRegistry *registry, InputController *input, QObject *parent)
    : QObject(parent)
    , m_service(service)
    , m_registry(registry)
    , m_input(input)
{
    connect(m_service, &KeymapService::changed, this, [this] {
        ++m_revision;
        Q_EMIT changed();
    });
    if (m_input) {
        connect(m_input, &InputController::captured, this, [this](const InputChord &chord) {
            // The answer first: the page decides what to do before it sees
            // the capture end.
            m_capturing = false;
            Q_EMIT captured(chord.toString(), chordText(chord));
            Q_EMIT capturingChanged();
        });
        connect(m_input, &InputController::captureCancelled, this, [this] { setCapturing(false); });
    }
}

void KeymapVm::notifyLanguageChanged()
{
    ++m_revision;
    Q_EMIT changed();
}

bool KeymapVm::customized() const
{
    for (const KeyCommand &c : keyCommands())
        if (m_service->isChanged(c.binding))
            return true;
    // Inputs given to something outside the list, or taken from it.
    return m_service->keymap()->bindings().size() != m_service->preset().bindings().size();
}

QString KeymapVm::titleOf(const Binding &binding) const
{
    for (const KeyCommand &c : keyCommands())
        if (c.binding == binding)
            return keyCommandText(c.title);
    const auto info = m_registry->info(binding.actionId);
    return info ? info->title : binding.actionId;
}

QVariantList KeymapVm::commands(const QString &query) const
{
    const QString q = query.trimmed();
    QVariantList out;
    for (const KeyCommandGroup &group : keyCommandGroups()) {
        const QString groupTitle = keyCommandText(group.title);
        for (const KeyCommand &c : keyCommands()) {
            if (c.group != group.id)
                continue;
            const QString title = keyCommandText(c.title);
            QVariantList inputs;
            QStringList texts;
            for (const auto &[chord, binding] : m_service->keymap()->bindingsFor(c.binding)) {
                const QString text = chordText(chord);
                texts << text;
                inputs.append(QVariantMap{{QStringLiteral("input"), chord.toString()}, {QStringLiteral("text"), text}});
            }
            if (!q.isEmpty() && !title.contains(q, Qt::CaseInsensitive) && !groupTitle.contains(q, Qt::CaseInsensitive)
                && !c.title.contains(q, Qt::CaseInsensitive)
                && std::ranges::none_of(texts, [&](const QString &t) { return t.compare(q, Qt::CaseInsensitive) == 0; }))
                continue;
            out.append(QVariantMap{
                {QStringLiteral("action"), c.binding.actionId},
                {QStringLiteral("arg"), c.binding.arg},
                {QStringLiteral("group"), group.id},
                {QStringLiteral("groupTitle"), groupTitle},
                {QStringLiteral("title"), title},
                {QStringLiteral("changed"), m_service->isChanged(c.binding)},
                {QStringLiteral("inputs"), inputs},
            });
        }
    }
    return out;
}

QVariantMap KeymapVm::keyLayer(int modifiers) const
{
    QVariantMap out;
    for (const auto &[chord, binding] : m_service->keymap()->bindings())
        if (chord.kind == InputChord::Kind::Key && chord.modifiers == Qt::KeyboardModifiers(modifiers))
            out.insert(QString::number(chord.key), titleOf(binding));
    return out;
}

QString KeymapVm::keyInput(int key, int modifiers) const
{
    return InputChord::keyPress(key, Qt::KeyboardModifiers(modifiers)).toString();
}

QString KeymapVm::inputText(const QString &input) const
{
    const auto chord = InputChord::parse(input);
    return chord ? chordText(*chord) : input;
}

QString KeymapVm::usedBy(const QString &input) const
{
    const auto chord = InputChord::parse(input);
    if (!chord)
        return {};
    const auto binding = m_service->keymap()->lookup(*chord);
    return binding ? titleOf(*binding) : QString();
}

void KeymapVm::startCapture()
{
    if (!m_input)
        return;
    m_input->startCapture();
    setCapturing(true);
}

void KeymapVm::cancelCapture()
{
    if (m_input)
        m_input->cancelCapture();
    setCapturing(false);
}

void KeymapVm::setCapturing(bool capturing)
{
    if (m_capturing == capturing)
        return;
    m_capturing = capturing;
    Q_EMIT capturingChanged();
}

} // namespace ol
