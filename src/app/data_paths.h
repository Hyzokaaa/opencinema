// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>

namespace ol {

// Where settings, history and logs live. Portable mode: a "portable.flag"
// file next to the executable keeps everything in a "data" folder beside it
// (USB sticks, unzipped Windows builds). Otherwise the per-user app data
// directory. Call after QCoreApplication exists.
QString dataDirectory();
bool isPortable();

} // namespace ol
