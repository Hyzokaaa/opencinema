# SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
# SPDX-License-Identifier: GPL-3.0-or-later

# Only library allowed to include <mpv/*.h>.
qt_add_library(ol_backend_mpv STATIC)

qt_add_qml_module(ol_backend_mpv
    URI OpenLumiere.Video
    VERSION 1.0
    SOURCES
        mpv_handle.h mpv_handle.cpp
        mpv_backend.h mpv_backend.cpp
        mpv_video_item.h mpv_video_item.cpp
        mpv_thumbnailer.h mpv_thumbnailer.cpp
)

target_include_directories(ol_backend_mpv PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(ol_backend_mpv
    PUBLIC ol_core
    PRIVATE Qt6::Gui Qt6::Quick Qt6::OpenGL ol_mpv
)
