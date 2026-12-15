// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

namespace ol {

// Headless check used by CI and packaging: creates an mpv core with
// vo=null/ao=null, plays a generated clip to the end and prints a JSON
// report to stdout. Needs a running QCoreApplication. Returns the exit code.
int runSelfTest(int timeoutMs);

} // namespace ol
