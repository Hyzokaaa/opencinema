// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "media.h"

#include <QLocale>
#include <QStringList>

#include <algorithm>

namespace oc {

namespace {

QLocale::Language languageOf(const Track &track)
{
    if (track.language.isEmpty())
        return QLocale::AnyLanguage;
    return QLocale::codeToLanguage(track.language);
}

} // namespace

bool MediaSource::isSubtitleFile() const
{
    static const QStringList kSuffixes{QStringLiteral("srt"), QStringLiteral("ass"), QStringLiteral("ssa"),
                                       QStringLiteral("vtt"), QStringLiteral("sub"), QStringLiteral("sup")};
    const QString name = fileName();
    const qsizetype dot = name.lastIndexOf(QLatin1Char('.'));
    return dot > 0 && kSuffixes.contains(name.mid(dot + 1).toLower());
}

TrackList tracksOfType(const TrackList &tracks, TrackType type)
{
    TrackList out;
    for (const Track &t : tracks)
        if (t.type == type)
            out.append(t);
    std::ranges::sort(out, {}, &Track::id);
    return out;
}

QString trackLabel(const Track &track)
{
    QStringList parts;
    if (!track.title.isEmpty())
        parts << track.title;
    const QLocale::Language language = languageOf(track);
    if (language != QLocale::AnyLanguage)
        parts << QLocale::languageToString(language);
    else if (!track.language.isEmpty())
        parts << track.language;
    if (parts.isEmpty())
        parts << QStringLiteral("#%1").arg(track.id);
    return parts.join(QStringLiteral(" · "));
}

QString trackShortName(const Track &track)
{
    const QLocale::Language language = languageOf(track);
    if (language == QLocale::AnyLanguage)
        return {};
    QString code = QLocale::languageToCode(language, QLocale::ISO639Part1);
    if (code.isEmpty())
        code = track.language.left(3);
    return code.toUpper();
}

} // namespace oc
