// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

.pragma library

// 75 → "1:15", 3725 → "1:02:05". Negative or unknown → "0:00".
function time(seconds) {
    let s = Math.floor(Number(seconds))
    if (!isFinite(s) || s < 0)
        s = 0
    const h = Math.floor(s / 3600)
    const m = Math.floor((s % 3600) / 60)
    const sec = s % 60
    const pad = n => (n < 10 ? "0" : "") + n
    return h > 0 ? h + ":" + pad(m) + ":" + pad(sec) : m + ":" + pad(sec)
}

// 1 → "1.0", 1.25 → "1.25" (decimal separator from the locale).
function speed(factor, locale) {
    const f = Number(factor)
    const decimals = Math.abs(f * 10 - Math.round(f * 10)) > 1e-6 ? 2 : 1
    return f.toLocaleString(locale, "f", decimals)
}

// 0.35 → "+0.35 s", 0 → "0.00 s".
function delay(seconds, locale) {
    const d = Number(seconds)
    return (d > 0 ? "+" : "") + d.toLocaleString(locale, "f", 2) + " s"
}

// "+5", "0", "-10": an adjustment around its neutral value.
function signedNumber(n) {
    return (n > 0 ? "+" : "") + n
}
