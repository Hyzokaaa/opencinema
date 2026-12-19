// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "picture_controls.h"

#include "action_registry.h"
#include "i_player_backend.h"
#include "osd.h"
#include "player_state.h"

#include <algorithm>
#include <cmath>

namespace ol {

namespace {

QString signedNumber(int value)
{
    return value > 0 ? QStringLiteral("+%1").arg(value) : QString::number(value);
}

} // namespace

const QStringList &PictureControls::aspects()
{
    static const QStringList list{QString(), QStringLiteral("16:9"), QStringLiteral("4:3"), QStringLiteral("2.35:1"),
                                  QStringLiteral("1.85:1")};
    return list;
}

PictureControls::PictureControls(IPlayerBackend *backend, Osd *osd, QObject *parent)
    : QObject(parent)
    , m_backend(backend)
    , m_osd(osd)
{
}

void PictureControls::apply(const PictureSettings &next, const QString &message)
{
    m_picture = next;
    m_backend->setPicture(m_picture);
    m_osd->show(message);
    Q_EMIT changed();
}

Result<void> PictureControls::registerInto(ActionRegistry &registry)
{
    const auto whenMedia = [this] { return m_backend->state()->hasMedia(); };
    const auto aspectText = [](const QString &aspect) {
        return aspect.isEmpty() ? tr("Aspect ratio: the video's own") : tr("Aspect ratio: %1").arg(aspect);
    };
    const auto step = [this](int PictureSettings::*field, const QVariant &arg, const char *label) {
        PictureSettings p = m_picture;
        p.*field = std::clamp(p.*field + qRound(arg.toDouble()), -100, 100);
        apply(p, tr(label).arg(signedNumber(p.*field)));
    };
    const QList<Action> actions{
        {QStringLiteral("video.aspect"), QStringLiteral(QT_TR_NOOP("Aspect ratio")),
         [this, aspectText](const QVariant &arg) {
             const QString aspect = arg.toString();
             if (!aspects().contains(aspect))
                 return;
             PictureSettings p = m_picture;
             p.aspect = aspect;
             apply(p, aspectText(aspect));
         },
         whenMedia},
        {QStringLiteral("video.aspectCycle"), QStringLiteral(QT_TR_NOOP("Next aspect ratio")),
         [this, aspectText](const QVariant &) {
             PictureSettings p = m_picture;
             p.aspect = aspects().at((aspects().indexOf(p.aspect) + 1) % aspects().size());
             apply(p, aspectText(p.aspect));
         },
         whenMedia},
        {QStringLiteral("video.zoomStep"), QStringLiteral(QT_TR_NOOP("Zoom")),
         [this](const QVariant &arg) {
             PictureSettings p = m_picture;
             p.zoom = std::clamp(std::round((p.zoom + arg.toDouble()) * 10.0) / 10.0, -5.0, 20.0);
             apply(p, tr("Zoom: %1 %").arg(qRound(100 + p.zoom * 10)));
         },
         whenMedia},
        {QStringLiteral("video.fill"), QStringLiteral(QT_TR_NOOP("Fill the window")),
         [this](const QVariant &) {
             PictureSettings p = m_picture;
             p.fill = !p.fill;
             apply(p, p.fill ? tr("Filling the window") : tr("Whole picture"));
         },
         whenMedia},
        {QStringLiteral("video.rotate"), QStringLiteral(QT_TR_NOOP("Rotate 90°")),
         [this](const QVariant &) {
             PictureSettings p = m_picture;
             p.rotation = (p.rotation + 90) % 360;
             apply(p, tr("Rotation: %1°").arg(p.rotation));
         },
         whenMedia},
        {QStringLiteral("video.brightnessStep"), QStringLiteral(QT_TR_NOOP("Brightness")),
         [step](const QVariant &arg) { step(&PictureSettings::brightness, arg, QT_TR_NOOP("Brightness %1")); },
         whenMedia},
        {QStringLiteral("video.contrastStep"), QStringLiteral(QT_TR_NOOP("Contrast")),
         [step](const QVariant &arg) { step(&PictureSettings::contrast, arg, QT_TR_NOOP("Contrast %1")); },
         whenMedia},
        {QStringLiteral("video.saturationStep"), QStringLiteral(QT_TR_NOOP("Saturation")),
         [step](const QVariant &arg) { step(&PictureSettings::saturation, arg, QT_TR_NOOP("Saturation %1")); },
         whenMedia},
        {QStringLiteral("video.resetPicture"), QStringLiteral(QT_TR_NOOP("Reset picture")),
         [this](const QVariant &) { apply(PictureSettings{}, tr("Picture as it comes")); },
         [this] { return !m_picture.isDefault(); }},
    };
    for (Action a : actions) {
        a.context = staticMetaObject.className();
        if (auto r = registry.add(a); !r)
            return r;
    }
    return {};
}

} // namespace ol
