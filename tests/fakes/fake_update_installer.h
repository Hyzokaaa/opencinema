// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "i_update_installer.h"

#include <QFuture>
#include <QPromise>

#include <memory>

namespace ol {

// Installs nothing: remembers what it was asked and finishes when the test
// says so.
class FakeUpdateInstaller final : public IUpdateInstaller
{
public:
    QString packageSuffix() const override { return suffix; }
    bool updatesFromRepository() const override { return fromRepository; }
    std::optional<bool> fixedExperimental() const override { return experimental; }
    QFuture<Result<void>> installExperimental() override
    {
        ++experimentalInstalls;
        return QtFuture::makeReadyValueFuture(Result<void>{});
    }
    int experimentalInstalls = 0;

    QFuture<Result<void>> install(const QUrl &package, const QUrl &checksums,
                                  std::function<void(double)> progress) override
    {
        asked << package << checksums;
        report = std::move(progress);
        promise = std::make_shared<QPromise<Result<void>>>();
        promise->start();
        return promise->future();
    }

    void finish(Result<void> result)
    {
        promise->addResult(std::move(result));
        promise->finish();
    }

    QString suffix = QStringLiteral("-windows-x64-setup.exe");
    bool fromRepository = false;
    std::optional<bool> experimental;
    QList<QUrl> asked;
    std::function<void(double)> report;
    std::shared_ptr<QPromise<Result<void>>> promise;
};

} // namespace ol
