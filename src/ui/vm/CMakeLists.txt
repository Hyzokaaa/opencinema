# SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
# SPDX-License-Identifier: GPL-3.0-or-later

# View-models: adapt core state for QML. Depends on core only.
qt_add_library(ol_ui_vm STATIC)

qt_add_qml_module(ol_ui_vm
    URI OpenLumiere.Vm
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
        recent_vm.h recent_vm.cpp
        input_controller.h input_controller.cpp
        keymap_vm.h keymap_vm.cpp
        thumbnails_vm.h thumbnails_vm.cpp
        picture_vm.h picture_vm.cpp
)

target_include_directories(ol_ui_vm PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ol_ui_vm PUBLIC ol_core Qt6::Gui Qt6::Qml)
