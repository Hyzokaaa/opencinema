// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>
#include <QStringList>

#include <compare>
#include <optional>

namespace ol {

// A release number, "0.1.0-beta.2" or "v1.2.0", ordered as Semantic
// Versioning orders them: 0.1.0-beta.2 < 0.1.0-beta.10 < 0.1.0 < 0.1.1.
// Experimental builds add "+dev.N" (N: commits on main), which, unlike other
// build metadata, counts: 0.1.0-beta.2 < 0.1.0-beta.2+dev.40 < 0.1.0-beta.3.
struct AppVersion
{
    int major = 0;
    int minor = 0;
    int patch = 0;
    QStringList prerelease; // "beta.2" → {"beta", "2"}; empty: a final release
    int dev = 0;            // "+dev.40" → 40; 0: a release

    // Accepts an optional leading "v"; of "+build" metadata only "+dev.N"
    // is kept.
    static std::optional<AppVersion> parse(QStringView text);

    bool isPrerelease() const { return !prerelease.isEmpty(); }
    bool isDev() const { return dev > 0; }
    QString toString() const;

    friend std::strong_ordering operator<=>(const AppVersion &a, const AppVersion &b);
    friend bool operator==(const AppVersion &a, const AppVersion &b) { return (a <=> b) == 0; }
};

} // namespace ol
