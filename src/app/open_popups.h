// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

class QQuickWindow;

namespace ol {

// Whether a Qt Quick popup (menu, dialog, drop-down list) is open in the
// window. While one is, the mouse wheel belongs to it and not to the volume.
bool hasOpenPopup(const QQuickWindow *window);

} // namespace ol
