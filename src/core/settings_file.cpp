// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "settings_file.h"

#include "settings_store.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLoggingCategory>
#include <QSaveFile>

Q_LOGGING_CATEGORY(lcSettings, "ol.settings")

namespace ol {

SettingsFile::SettingsFile(SettingsStore *store, QString path, QObject *parent)
    : QObject(parent)
    , m_store(store)
    , m_path(std::move(path))
{
    m_writer.setMaxThreadCount(1);
    m_saveTimer.setSingleShot(true);
    m_saveTimer.setInterval(kSaveDelayMs);
    connect(&m_saveTimer, &QTimer::timeout, this, &SettingsFile::flush);
    connect(store, &SettingsStore::changed, this, &SettingsFile::scheduleSave);
}

SettingsFile::~SettingsFile()
{
    if (m_saveTimer.isActive())
        flush();
    m_writer.waitForDone();
}

void SettingsFile::load()
{
    QFile file(m_path);
    if (!file.exists())
        return;
    if (!file.open(QIODevice::ReadOnly)) {
        qCWarning(lcSettings).noquote() << "cannot read" << m_path << file.errorString();
        return;
    }
    const auto warnings = m_store->loadJson(file.readAll());
    // Loading emits changed(); that is not a reason to write the file back.
    m_saveTimer.stop();
    if (!warnings) {
        // Keep the user's file (maybe from a newer version) as it is.
        m_readOnly = true;
        qCWarning(lcSettings).noquote() << warnings.error().message << "- using defaults, file left untouched";
        return;
    }
    for (const QString &w : *warnings)
        qCWarning(lcSettings).noquote() << w;
}

void SettingsFile::flush()
{
    m_saveTimer.stop();
    if (m_readOnly)
        return;
    const QByteArray json = m_store->toJson();
    const QString path = m_path;
    m_writer.start([json, path] {
        QDir().mkpath(QFileInfo(path).absolutePath());
        QSaveFile out(path);
        if (!out.open(QIODevice::WriteOnly) || out.write(json) != json.size() || !out.commit())
            qCWarning(lcSettings).noquote() << "cannot write" << path << out.errorString();
    });
}

void SettingsFile::scheduleSave()
{
    m_saveTimer.start();
}

} // namespace ol
