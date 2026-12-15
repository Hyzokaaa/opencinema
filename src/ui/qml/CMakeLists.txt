# SPDX-FileCopyrightText: 2026 The OpenCinema Authors
# SPDX-License-Identifier: GPL-3.0-or-later

# Views. Only uses types registered by OpenCinema.Vm (and the neutral
# VideoSurface). No business logic.
qt_add_library(oc_ui_qml STATIC)

set_source_files_properties(Theme.qml Icons.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(oc_ui_qml
    URI OpenCinema.Ui
    VERSION 1.0
    QML_FILES
        Main.qml
        Theme.qml
        Icons.qml
        Format.js
        SvgIcon.qml
        IconButton.qml
        PillButton.qml
        SeekBar.qml
        VolumeSlider.qml
        ControlBar.qml
        SidePanel.qml
        StyledMenu.qml
        ActionMenuItem.qml
        MenuLine.qml
        PlayerMenu.qml
        SettingsDialog.qml
        TitleBar.qml
        UpdatePrompt.qml
        ResizeEdges.qml
    IMPORTS OpenCinema.Vm OpenCinema.Video
)

target_link_libraries(oc_ui_qml PRIVATE Qt6::Quick)
