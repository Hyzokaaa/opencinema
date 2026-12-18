// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "keymap.h"
#include "result.h"

#include <QObject>

namespace ol {

class ActionRegistry;
class SettingsStore;

// The keymap in use: the preset chosen in Options ("keyboard.preset") with
// the user's changes on top. Only the changes are stored
// ("keyboard.bindings": what each changed input does now, or that it does
// nothing), so a preset that gains a key later still brings it.
//
// Actions, all with an argument:
//   "keymap.bind"   {input, action, arg}: input does that now (whatever it did before)
//   "keymap.unbind" input: does nothing now
//   "keymap.reset"  {action, arg}: that command gets the preset's inputs back
//   "keymap.resetAll": the preset as it comes
// Inputs are InputChord text ("Ctrl+S", "WheelUp").
class KeymapService final : public QObject
{
    Q_OBJECT

public:
    explicit KeymapService(SettingsStore *settings, QObject *parent = nullptr);

    // Always the same object, updated in place.
    const Keymap *keymap() const { return &m_keymap; }
    const Keymap &preset() const { return m_preset; }
    // The command has inputs other than the preset's.
    bool isChanged(const Binding &command) const;

    Result<void> registerInto(ActionRegistry &registry);

Q_SIGNALS:
    void changed();

private:
    void rebuild();
    void store(const Keymap &keymap);
    static Binding commandFrom(const QVariant &arg);

    SettingsStore *m_settings;
    Keymap m_preset;
    Keymap m_keymap;
};

} // namespace ol
