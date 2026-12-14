// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>

namespace oc {

// Routes Qt logging (oc.* categories included) to stderr and to a rotating
// file in the app data directory. Returns the log file path, or an empty
// string if the file could not be opened (stderr keeps working).
QString installLogging();

} // namespace oc
