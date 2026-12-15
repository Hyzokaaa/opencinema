// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "release_feed.h"

#include <QCoreApplication>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPromise>
#include <QUrl>

namespace ol {

namespace {

const QUrl kReleasesUrl(QStringLiteral("https://api.github.com/repos/Hyzokaaa/openlumiere/releases?per_page=30"));
constexpr int kTimeoutMs = 20000;
// The answer is a few hundred kB at most; anything bigger is not it.
constexpr qint64 kMaxBytes = 4 * 1024 * 1024;

class GitHubReleaseFeed final : public IReleaseFeed
{
public:
    QFuture<Result<QList<ReleaseInfo>>> fetch() override
    {
        auto promise = std::make_shared<QPromise<Result<QList<ReleaseInfo>>>>();
        promise->start();
        QNetworkRequest request(kReleasesUrl);
        request.setHeader(QNetworkRequest::UserAgentHeader,
                          QStringLiteral("OpenLumiere/%1").arg(QCoreApplication::applicationVersion()));
        request.setRawHeader("Accept", "application/vnd.github+json");
        request.setTransferTimeout(kTimeoutMs);
        // Never leaves HTTPS (QNetworkRequest's default policy already
        // refuses https → http redirects).
        request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
        QNetworkReply *reply = m_network.get(request);
        QObject::connect(reply, &QNetworkReply::finished, reply, [reply, promise] {
            reply->deleteLater();
            if (reply->error() != QNetworkReply::NoError) {
                promise->addResult(fail(Error::Code::Unknown, reply->errorString()));
            } else if (reply->bytesAvailable() > kMaxBytes) {
                promise->addResult(fail(Error::Code::InvalidArgument, QStringLiteral("release list too large")));
            } else {
                promise->addResult(parseGitHubReleases(reply->readAll()));
            }
            promise->finish();
        });
        return promise->future();
    }

private:
    QNetworkAccessManager m_network;
};

} // namespace

std::unique_ptr<IReleaseFeed> createReleaseFeed()
{
    return std::make_unique<GitHubReleaseFeed>();
}

} // namespace ol
