// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>

namespace ol {

// Routes Qt logging (oc.* categories included) to stderr and to a rotating
// file in <dataDir>/logs. Returns the log file path, or an empty string if
// the file could not be opened (stderr keeps working).
QString installLogging(const QString &dataDir);

} // namespace ol
