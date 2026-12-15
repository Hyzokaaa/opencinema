// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "updates_vm.h"

#include "update_checker.h"

namespace ol {

UpdatesVm::UpdatesVm(const UpdateChecker *checker, QObject *parent)
    : QObject(parent)
    , m_checker(checker)
{
    connect(checker, &UpdateChecker::changed, this, &UpdatesVm::changed);
}

QString UpdatesVm::version() const
{
    return m_checker->availableVersion();
}

QString UpdatesVm::currentVersion() const
{
    return m_checker->currentVersion();
}

bool UpdatesVm::promptVisible() const
{
    return m_checker->promptVisible();
}

} // namespace ol
