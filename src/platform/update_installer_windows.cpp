// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "update_installer.h"

#include "i_release_feed.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLoggingCategory>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QPromise>
#include <QProcess>

#include <memory>

Q_LOGGING_CATEGORY(lcInstaller, "ol.installer")

namespace ol {

namespace {

constexpr qint64 kMaxChecksums = 64 * 1024;
constexpr qint64 kMaxPackage = 512LL * 1024 * 1024;
constexpr int kIdleTimeoutMs = 60 * 1000;

// Written by the setup program next to the executable (installer.iss).
bool installedBySetup()
{
    return QFileInfo::exists(QCoreApplication::applicationDirPath() + QStringLiteral("/installed-by-setup"));
}

QNetworkRequest request(const QUrl &url)
{
    QNetworkRequest r(url);
    r.setHeader(QNetworkRequest::UserAgentHeader,
                QStringLiteral("OpenLumiere/%1").arg(QCoreApplication::applicationVersion()));
    r.setTransferTimeout(kIdleTimeoutMs);
    r.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    return r;
}

class WindowsUpdateInstaller final : public IUpdateInstaller
{
public:
    QString packageSuffix() const override
    {
        return installedBySetup() ? QStringLiteral("-windows-x64-setup.exe") : QString();
    }

    QFuture<Result<void>> install(const QUrl &package, const QUrl &checksums,
                                  std::function<void(double)> progress) override
    {
        auto promise = std::make_shared<QPromise<Result<void>>>();
        promise->start();
        const auto done = [promise](Result<void> r) {
            promise->addResult(std::move(r));
            promise->finish();
        };
        const QString name = package.fileName();
        // First the list of checksums (small), then the package itself.
        QNetworkReply *sums = m_network.get(request(checksums));
        QObject::connect(sums, &QNetworkReply::finished, sums, [this, sums, package, name, progress, done] {
            sums->deleteLater();
            const QByteArray body = sums->read(kMaxChecksums);
            if (sums->error() != QNetworkReply::NoError) {
                done(fail(Error::Code::Engine, QStringLiteral("checksums: %1").arg(sums->errorString())));
                return;
            }
            const auto expected = checksumFor(body, name);
            if (!expected) {
                done(fail(Error::Code::InvalidArgument, QStringLiteral("no checksum for %1").arg(name)));
                return;
            }
            download(package, *expected, progress, done);
        });
        return promise->future();
    }

private:
    void download(const QUrl &package, const QByteArray &expected, const std::function<void(double)> &progress,
                  const std::function<void(Result<void>)> &done)
    {
        const QString dir = QDir::temp().filePath(QStringLiteral("openlumiere-update"));
        QDir().mkpath(dir);
        const QString path = QDir(dir).filePath(package.fileName());
        auto file = std::make_shared<QFile>(path);
        if (!file->open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            done(fail(Error::Code::Engine, QStringLiteral("cannot write %1").arg(path)));
            return;
        }
        auto hash = std::make_shared<QCryptographicHash>(QCryptographicHash::Sha256);
        QNetworkReply *reply = m_network.get(request(package));
        QObject::connect(reply, &QNetworkReply::readyRead, reply, [reply, file, hash] {
            const QByteArray chunk = reply->readAll();
            hash->addData(chunk);
            if (file->write(chunk) != chunk.size() || file->size() > kMaxPackage)
                reply->abort();
        });
        QObject::connect(reply, &QNetworkReply::downloadProgress, reply, [progress](qint64 received, qint64 total) {
            if (total > 0 && progress)
                progress(double(received) / double(total));
        });
        QObject::connect(reply, &QNetworkReply::finished, reply, [reply, file, hash, path, expected, done] {
            reply->deleteLater();
            const QByteArray rest = reply->readAll();
            hash->addData(rest);
            file->write(rest);
            file->close();
            if (reply->error() != QNetworkReply::NoError) {
                QFile::remove(path);
                done(fail(Error::Code::Engine, QStringLiteral("download: %1").arg(reply->errorString())));
                return;
            }
            if (hash->result().toHex() != expected) {
                QFile::remove(path);
                done(fail(Error::Code::InvalidArgument, QStringLiteral("checksum mismatch for %1").arg(path)));
                return;
            }
            // Silent update: the setup closes this app, replaces it and opens
            // it again (/RELAUNCH=1, see installer.iss).
            const QStringList args{QStringLiteral("/VERYSILENT"), QStringLiteral("/SUPPRESSMSGBOXES"),
                                   QStringLiteral("/NORESTART"), QStringLiteral("/CLOSEAPPLICATIONS"),
                                   QStringLiteral("/RELAUNCH=1")};
            if (!QProcess::startDetached(path, args)) {
                done(fail(Error::Code::Engine, QStringLiteral("cannot start %1").arg(path)));
                return;
            }
            qCInfo(lcInstaller).noquote() << "started" << path;
            done({});
        });
    }

    QNetworkAccessManager m_network;
};

} // namespace

std::unique_ptr<IUpdateInstaller> createUpdateInstaller()
{
    return std::make_unique<WindowsUpdateInstaller>();
}

} // namespace ol
