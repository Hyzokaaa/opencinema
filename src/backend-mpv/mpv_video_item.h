// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QQuickFramebufferObject>
#include <QUrl>
#include <QVariantMap>
#include <QtQmlIntegration/qqmlintegration.h>

#include <memory>

namespace oc {

class MpvHandle;

// Phase 0 spike: a QML item that owns an mpv core and draws it through the
// libmpv OpenGL render API. Requires the scene graph to run on OpenGL.
class MpvVideoItem : public QQuickFramebufferObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QUrl source READ source WRITE setSource NOTIFY sourceChanged)
    Q_PROPERTY(QString hwdec READ hwdec WRITE setHwdec NOTIFY hwdecChanged)
    Q_PROPERTY(bool paused READ paused NOTIFY pausedChanged)
    Q_PROPERTY(QVariantMap stats READ stats NOTIFY statsChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)

public:
    explicit MpvVideoItem(QQuickItem *parent = nullptr);
    ~MpvVideoItem() override;

    Renderer *createRenderer() const override;

    QUrl source() const { return m_source; }
    void setSource(const QUrl &source);

    QString hwdec() const { return m_hwdec; }
    void setHwdec(const QString &hwdec);

    bool paused() const { return m_paused; }
    QVariantMap stats() const { return m_stats; }
    QString error() const { return m_error; }

    Q_INVOKABLE void togglePause();
    Q_INVOKABLE void seekRelative(double seconds);

Q_SIGNALS:
    void sourceChanged();
    void hwdecChanged();
    void pausedChanged();
    void statsChanged();
    void errorChanged();
    void fileLoaded();
    void endOfFile();

protected:
    void componentComplete() override;

private:
    void load();
    void onPropertyChanged(const QByteArray &name, const QVariant &value);
    void setError(const QString &error);

    std::shared_ptr<MpvHandle> m_mpv;
    QUrl m_source;
    QString m_hwdec = QStringLiteral("auto-safe");
    bool m_paused = false;
    bool m_renderReady = false;
    QVariantMap m_stats;
    QString m_error;
};

} // namespace oc
