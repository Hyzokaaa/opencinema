// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "update_installer.h"

namespace ol {

namespace {

class NoUpdateInstaller final : public IUpdateInstaller
{
public:
    QString packageSuffix() const override { return {}; }
    QFuture<Result<void>> install(const QUrl &, const QUrl &, std::function<void(double)>) override
    {
        return QtFuture::makeReadyValueFuture(Result<void>(fail(Error::Code::Unsupported, QStringLiteral("cannot install here"))));
    }
};

} // namespace

std::unique_ptr<IUpdateInstaller> createUpdateInstaller(std::function<QString()>)
{
    return std::make_unique<NoUpdateInstaller>();
}

} // namespace ol
