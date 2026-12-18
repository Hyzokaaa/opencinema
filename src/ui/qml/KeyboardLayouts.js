// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

// Drawn keyboards for Options › Keyboard and mouse. A key: {k: Qt key (0 for
// none), l: label, w: width in key units (1 by default), m: the modifier it
// toggles}. A key with k 0 and no label is a gap. Rows of the main block
// are 15 units wide; the navigation block is 3.
.pragma library

function key(k, l, w) { return { k: k, l: l, w: w || 1 } }
function gap(w) { return { k: 0, l: "", w: w } }
function mod(m, l, w) { return { k: 0, l: l, w: w, m: m } }

function letters(text) {
    const out = []
    for (const c of text)
        out.push(key(c.toUpperCase().charCodeAt(0), c.toUpperCase()))
    return out
}

function fRow(Qt) {
    const row = [key(Qt.Key_Escape, "Esc"), gap(1)]
    for (let i = 1; i <= 12; ++i) {
        row.push(key(Qt.Key_F1 + i - 1, "F" + i))
        if (i === 4 || i === 8)
            row.push(gap(0.5))
    }
    return row
}

function bottomRow(Qt) {
    return [mod(Qt.ControlModifier, "Ctrl", 1.25), mod(Qt.MetaModifier, "Meta", 1.25), mod(Qt.AltModifier, "Alt", 1.25),
            key(Qt.Key_Space, "", 6.25), mod(Qt.AltModifier, "Alt", 1.25), mod(Qt.MetaModifier, "Meta", 1.25),
            key(Qt.Key_Menu, "☰", 1.25), mod(Qt.ControlModifier, "Ctrl", 1.25)]
}

function navigation(Qt) {
    return [
        [key(Qt.Key_Print, "Impr"), key(Qt.Key_ScrollLock, "Bloq"), key(Qt.Key_Pause, "Pausa")],
        [key(Qt.Key_Insert, "Ins"), key(Qt.Key_Home, "Inicio"), key(Qt.Key_PageUp, "RePág")],
        [key(Qt.Key_Delete, "Supr"), key(Qt.Key_End, "Fin"), key(Qt.Key_PageDown, "AvPág")],
        [],
        [gap(1), key(Qt.Key_Up, "↑"), gap(1)],
        [key(Qt.Key_Left, "←"), key(Qt.Key_Down, "↓"), key(Qt.Key_Right, "→")],
    ]
}

function navigationEn(Qt) {
    const n = navigation(Qt)
    n[0] = [key(Qt.Key_Print, "PrtSc"), key(Qt.Key_ScrollLock, "ScrLk"), key(Qt.Key_Pause, "Pause")]
    n[1] = [key(Qt.Key_Insert, "Ins"), key(Qt.Key_Home, "Home"), key(Qt.Key_PageUp, "PgUp")]
    n[2] = [key(Qt.Key_Delete, "Del"), key(Qt.Key_End, "End"), key(Qt.Key_PageDown, "PgDn")]
    return n
}

// US (ANSI).
function us(Qt) {
    return {
        main: [
            fRow(Qt),
            [key(Qt.Key_QuoteLeft, "`")].concat(letters("1234567890"),
                [key(Qt.Key_Minus, "-"), key(Qt.Key_Equal, "="), key(Qt.Key_Backspace, "⌫", 2)]),
            [key(Qt.Key_Tab, "Tab", 1.5)].concat(letters("qwertyuiop"),
                [key(Qt.Key_BracketLeft, "["), key(Qt.Key_BracketRight, "]"), key(Qt.Key_Backslash, "\\", 1.5)]),
            [key(Qt.Key_CapsLock, "Caps", 1.75)].concat(letters("asdfghjkl"),
                [key(Qt.Key_Semicolon, ";"), key(Qt.Key_Apostrophe, "'"), key(Qt.Key_Return, "Enter", 2.25)]),
            [mod(Qt.ShiftModifier, "Shift", 2.25)].concat(letters("zxcvbnm"),
                [key(Qt.Key_Comma, ","), key(Qt.Key_Period, "."), key(Qt.Key_Slash, "/"), mod(Qt.ShiftModifier, "Shift", 2.75)]),
            bottomRow(Qt),
        ],
        navigation: navigationEn(Qt),
    }
}

// Spanish (ISO).
function es(Qt) {
    return {
        main: [
            fRow(Qt),
            [key(Qt.Key_masculine, "º")].concat(letters("1234567890"),
                [key(Qt.Key_Apostrophe, "'"), key(Qt.Key_exclamdown, "¡"), key(Qt.Key_Backspace, "⌫", 2)]),
            [key(Qt.Key_Tab, "Tab", 1.5)].concat(letters("qwertyuiop"),
                [key(Qt.Key_Dead_Grave, "`"), key(Qt.Key_Plus, "+"), key(Qt.Key_Return, "Intro", 1.5)]),
            [key(Qt.Key_CapsLock, "Mayús", 1.75)].concat(letters("asdfghjkl"),
                [key(Qt.Key_Ntilde, "Ñ"), key(Qt.Key_Dead_Acute, "´"), key(Qt.Key_Ccedilla, "Ç"), gap(1.25)]),
            [mod(Qt.ShiftModifier, "⇧", 1.25), key(Qt.Key_Less, "<")].concat(letters("zxcvbnm"),
                [key(Qt.Key_Comma, ","), key(Qt.Key_Period, "."), key(Qt.Key_Minus, "-"), mod(Qt.ShiftModifier, "⇧", 2.75)]),
            bottomRow(Qt),
        ],
        navigation: navigation(Qt),
    }
}

function forLocale(Qt, name) {
    return name.startsWith("es") ? es(Qt) : us(Qt)
}
