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
#include <QTemporaryFile>

#include <memory>
#include <optional>

#include <windows.h>

Q_LOGGING_CATEGORY(lcInstaller, "ol.installer")

namespace ol {

namespace {

constexpr qint64 kMaxChecksums = 64 * 1024;
constexpr qint64 kMaxPackage = 512LL * 1024 * 1024;
constexpr int kIdleTimeoutMs = 60 * 1000;

// How this copy was installed, which decides how it updates.
enum class Kind {
    Manual,   // a development build, or a folder it cannot write to
    Setup,    // by the setup program: it runs the new setup silently
    Portable, // from the zip: it swaps its folder for the new zip's
};

QString appDir()
{
    return QCoreApplication::applicationDirPath();
}

bool canWriteIn(const QString &dir)
{
    QTemporaryFile probe(dir + QStringLiteral("/.openlumiere-probe-XXXXXX"));
    return probe.open();
}

Kind kindOfCopy()
{
    // Markers written next to the executable by installer.iss and by the
    // CI step that makes the zip.
    if (QFileInfo::exists(appDir() + QStringLiteral("/installed-by-setup")))
        return Kind::Setup;
    if (!QFileInfo::exists(appDir() + QStringLiteral("/portable-copy")))
        return Kind::Manual;
    // The folder is renamed and a new one put beside it: both must be writable.
    QDir parent(appDir());
    if (!parent.cdUp() || !canWriteIn(appDir()) || !canWriteIn(parent.path()))
        return Kind::Manual;
    return Kind::Portable;
}

// Where the new copy is unpacked: beside this one, so that moving it in
// place is a rename on the same drive.
QString stagingDir()
{
    return QDir::cleanPath(appDir() + QStringLiteral("/../.openlumiere-update"));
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
        if (!m_kind)
            m_kind = kindOfCopy();
        switch (*m_kind) {
        case Kind::Setup:
            return QStringLiteral("-windows-x64-setup.exe");
        case Kind::Portable:
            return QStringLiteral("-windows-x64.zip");
        case Kind::Manual:
            break;
        }
        return {};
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
        QObject::connect(reply, &QNetworkReply::finished, reply, [this, reply, file, hash, path, expected, done] {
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
            if (path.endsWith(QStringLiteral(".zip"), Qt::CaseInsensitive)) {
                unpack(path, done);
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

    // Unpacks the zip beside this copy with the tar.exe Windows ships
    // (bsdtar, reads zip), then hands over to portable_update.ps1.
    void unpack(const QString &zip, const std::function<void(Result<void>)> &done)
    {
        const QString staging = stagingDir();
        QDir(staging).removeRecursively();
        if (!QDir().mkpath(staging)) {
            done(fail(Error::Code::Engine, QStringLiteral("cannot write %1").arg(staging)));
            return;
        }
        auto *tar = new QProcess;
        tar->setProgram(QDir(qEnvironmentVariable("SystemRoot")).filePath(QStringLiteral("System32/tar.exe")));
        tar->setArguments({QStringLiteral("-xf"), QDir::toNativeSeparators(zip), QStringLiteral("-C"),
                           QDir::toNativeSeparators(staging)});
        QObject::connect(tar, &QProcess::finished, tar, [tar, zip, staging, done](int code, QProcess::ExitStatus status) {
            tar->deleteLater();
            QFile::remove(zip);
            // The zip holds one folder, OpenLumiere/.
            const QString unpacked = QDir(staging).filePath(QStringLiteral("OpenLumiere"));
            if (status != QProcess::NormalExit || code != 0
                || !QFileInfo::exists(unpacked + QStringLiteral("/openlumiere.exe"))) {
                QDir(staging).removeRecursively();
                done(fail(Error::Code::Engine, QStringLiteral("cannot unpack %1 (tar exit %2)").arg(zip).arg(code)));
                return;
            }
            done(handOver(unpacked, staging));
        });
        QObject::connect(tar, &QProcess::errorOccurred, tar, [tar, staging, done](QProcess::ProcessError error) {
            if (error != QProcess::FailedToStart)
                return;
            tar->deleteLater();
            QDir(staging).removeRecursively();
            done(fail(Error::Code::Engine, QStringLiteral("cannot start tar.exe")));
        });
        tar->start();
    }

    // Starts the script that waits for this app to close, swaps the folders
    // and opens the new copy.
    static Result<void> handOver(const QString &unpacked, const QString &staging)
    {
        const QString script = QDir::temp().filePath(QStringLiteral("openlumiere-update.ps1"));
        QFile::remove(script);
        if (!QFile::copy(QStringLiteral(":/platform/portable_update.ps1"), script))
            return fail(Error::Code::Engine, QStringLiteral("cannot write %1").arg(script));
        QFile::setPermissions(script, QFile::ReadOwner | QFile::WriteOwner);
        QProcess ps;
        ps.setProgram(QStringLiteral("powershell.exe"));
        ps.setArguments({QStringLiteral("-NoProfile"), QStringLiteral("-ExecutionPolicy"), QStringLiteral("Bypass"),
                         QStringLiteral("-WindowStyle"), QStringLiteral("Hidden"), QStringLiteral("-File"),
                         QDir::toNativeSeparators(script), QStringLiteral("-ProcessId"),
                         QString::number(QCoreApplication::applicationPid()), QStringLiteral("-App"),
                         QDir::toNativeSeparators(appDir()), QStringLiteral("-New"),
                         QDir::toNativeSeparators(unpacked), QStringLiteral("-Staging"),
                         QDir::toNativeSeparators(staging)});
        ps.setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments *args) {
            args->flags |= CREATE_NO_WINDOW;
        });
        if (!ps.startDetached())
            return fail(Error::Code::Engine, QStringLiteral("cannot start powershell.exe"));
        qCInfo(lcInstaller).noquote() << "handed over to" << script;
        return {};
    }

    QNetworkAccessManager m_network;
    mutable std::optional<Kind> m_kind;
};

} // namespace

std::unique_ptr<IUpdateInstaller> createUpdateInstaller(std::function<QString()>)
{
    return std::make_unique<WindowsUpdateInstaller>();
}

} // namespace ol
