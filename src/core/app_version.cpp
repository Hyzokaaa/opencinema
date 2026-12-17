// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app_version.h"

#include <QRegularExpression>

namespace ol {

namespace {

// A number or a word made of letters, digits and dashes; numbers without
// leading zeros.
bool validIdentifier(const QString &id)
{
    static const QRegularExpression word(QStringLiteral("^[0-9A-Za-z-]+$"));
    if (!word.match(id).hasMatch())
        return false;
    bool numeric = false;
    id.toULongLong(&numeric);
    return !numeric || id == QLatin1String("0") || !id.startsWith(QLatin1Char('0'));
}

std::strong_ordering compareIdentifiers(const QString &a, const QString &b)
{
    bool aNumeric = false;
    bool bNumeric = false;
    const qulonglong an = a.toULongLong(&aNumeric);
    const qulonglong bn = b.toULongLong(&bNumeric);
    if (aNumeric && bNumeric)
        return an <=> bn;
    if (aNumeric != bNumeric)
        return aNumeric ? std::strong_ordering::less : std::strong_ordering::greater; // numbers sort first
    const int c = QString::compare(a, b, Qt::CaseSensitive);
    return c < 0 ? std::strong_ordering::less : c > 0 ? std::strong_ordering::greater : std::strong_ordering::equal;
}

} // namespace

std::optional<AppVersion> AppVersion::parse(QStringView text)
{
    static const QRegularExpression pattern(
        QStringLiteral(R"(^v?(0|[1-9]\d{0,8})\.(0|[1-9]\d{0,8})\.(0|[1-9]\d{0,8})(?:-([0-9A-Za-z.-]+))?(?:\+([0-9A-Za-z.-]+))?$)"));
    const auto m = pattern.matchView(text.trimmed());
    if (!m.hasMatch())
        return std::nullopt;
    AppVersion v;
    v.major = m.captured(1).toInt();
    v.minor = m.captured(2).toInt();
    v.patch = m.captured(3).toInt();
    if (m.hasCaptured(4)) {
        v.prerelease = m.captured(4).split(QLatin1Char('.'));
        for (const QString &id : std::as_const(v.prerelease))
            if (!validIdentifier(id))
                return std::nullopt;
    }
    static const QRegularExpression devBuild(QStringLiteral(R"(^dev\.([1-9]\d{0,8})$)"));
    if (const auto d = devBuild.match(m.captured(5)); d.hasMatch())
        v.dev = d.captured(1).toInt();
    return v;
}

QString AppVersion::toString() const
{
    QString s = QStringLiteral("%1.%2.%3").arg(major).arg(minor).arg(patch);
    if (isPrerelease())
        s += QLatin1Char('-') + prerelease.join(QLatin1Char('.'));
    if (isDev())
        s += QStringLiteral("+dev.%1").arg(dev);
    return s;
}

std::strong_ordering operator<=>(const AppVersion &a, const AppVersion &b)
{
    if (auto c = std::tie(a.major, a.minor, a.patch) <=> std::tie(b.major, b.minor, b.patch); c != 0)
        return c;
    // A final release is newer than any of its pre-releases.
    if (a.isPrerelease() != b.isPrerelease())
        return a.isPrerelease() ? std::strong_ordering::less : std::strong_ordering::greater;
    for (qsizetype i = 0; i < std::min(a.prerelease.size(), b.prerelease.size()); ++i)
        if (auto c = compareIdentifiers(a.prerelease[i], b.prerelease[i]); c != 0)
            return c;
    if (auto c = a.prerelease.size() <=> b.prerelease.size(); c != 0)
        return c;
    return a.dev <=> b.dev;
}

} // namespace ol
