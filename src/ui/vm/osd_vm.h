// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QString>
#include <QTimer>
#include <QtQmlIntegration/qqmlintegration.h>

namespace ol {

class Osd;

// Shows the latest Osd message for a short while.
class OsdVm : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Created by the application")

    Q_PROPERTY(QString text READ text NOTIFY textChanged)
    Q_PROPERTY(bool visible READ visible NOTIFY visibleChanged)

public:
    static constexpr int kDefaultTimeoutMs = 1500;

    explicit OsdVm(Osd *osd, int timeoutMs = kDefaultTimeoutMs, QObject *parent = nullptr);

    QString text() const { return m_text; }
    bool visible() const { return m_visible; }

Q_SIGNALS:
    void textChanged();
    void visibleChanged();

private:
    void show(const QString &text);
    void setVisible(bool visible);

    QString m_text;
    bool m_visible = false;
    QTimer m_hideTimer;
};

} // namespace ol
