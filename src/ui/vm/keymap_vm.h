// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "keymap.h"

#include <QObject>
#include <QVariant>
#include <QtQmlIntegration/qqmlintegration.h>

namespace ol {

class ActionRegistry;
class InputController;
class KeymapService;

// Options › Keyboard and mouse: every command with its inputs, the keys a
// drawn keyboard lights up, and capturing a new input. Changes go through
// the "keymap.*" actions.
class KeymapVm : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Created by the application")

    // Bumped on every change (and language change): bindings that call the
    // functions below depend on it.
    Q_PROPERTY(int revision READ revision NOTIFY changed)
    Q_PROPERTY(bool capturing READ capturing NOTIFY capturingChanged)
    Q_PROPERTY(bool customized READ customized NOTIFY changed)

public:
    // `input` may be null (no capture, as in tests of the page).
    KeymapVm(KeymapService *service, ActionRegistry *registry, InputController *input, QObject *parent = nullptr);

    int revision() const { return m_revision; }
    bool capturing() const { return m_capturing; }
    bool customized() const;

    // The commands whose title, group or input text contains `query` (all
    // when empty), in group order: {action, arg, group, groupTitle, title,
    // changed, inputs: [{input, text}]}.
    Q_INVOKABLE QVariantList commands(const QString &query = {}) const;
    // What each key does with exactly these modifiers: {"<Qt key>": title}.
    Q_INVOKABLE QVariantMap keyLayer(int modifiers) const;
    // The input of a key with modifiers ("Ctrl+S").
    Q_INVOKABLE QString keyInput(int key, int modifiers) const;
    // How people read an input here ("Ctrl+S", "Double click").
    Q_INVOKABLE QString inputText(const QString &input) const;
    // The title of what the input does now; empty if nothing.
    Q_INVOKABLE QString usedBy(const QString &input) const;

    // The next key, wheel notch, double or middle click arrives as
    // captured(); Escape or cancelCapture() ends it.
    Q_INVOKABLE void startCapture();
    Q_INVOKABLE void cancelCapture();

    void notifyLanguageChanged();

Q_SIGNALS:
    void changed();
    void capturingChanged();
    void captured(const QString &input, const QString &text);

private:
    QString titleOf(const Binding &binding) const;
    void setCapturing(bool capturing);

    KeymapService *m_service;
    ActionRegistry *m_registry;
    InputController *m_input;
    int m_revision = 0;
    bool m_capturing = false;
};

// Platform names for an input ("Ctrl+S", "⌘S", "Double click").
QString chordText(const InputChord &chord);

} // namespace ol
