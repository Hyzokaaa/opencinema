# SPDX-FileCopyrightText: 2026 The OpenCinema Authors
# SPDX-License-Identifier: GPL-3.0-or-later

# View-models: adapt core state for QML. Depends on core only.
qt_add_library(oc_ui_vm STATIC)

qt_add_qml_module(oc_ui_vm
    URI OpenCinema.Vm
    VERSION 1.0
    SOURCES
        player_vm.h player_vm.cpp
        actions_vm.h actions_vm.cpp
        osd_vm.h osd_vm.cpp
        shell_vm.h shell_vm.cpp
        playlist_vm.h playlist_vm.cpp
        subtitles_vm.h subtitles_vm.cpp
        settings_vm.h settings_vm.cpp
        updates_vm.h updates_vm.cpp
        input_controller.h input_controller.cpp
)

target_include_directories(oc_ui_vm PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(oc_ui_vm PUBLIC oc_core Qt6::Gui Qt6::Qml)
