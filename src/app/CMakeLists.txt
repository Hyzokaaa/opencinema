# SPDX-FileCopyrightText: 2026 The OpenCinema Authors
# SPDX-License-Identifier: GPL-3.0-or-later

qt_add_executable(opencinema
    main.cpp
    self_test.h self_test.cpp
)

qt_add_qml_module(opencinema
    URI OpenCinema.App
    VERSION 1.0
    QML_FILES qml/Main.qml
)

target_link_libraries(opencinema PRIVATE
    Qt6::Gui Qt6::Qml Qt6::Quick
    oc_backend_mpv oc_backend_mpvplugin
)

target_compile_definitions(opencinema PRIVATE OC_VERSION="${PROJECT_VERSION}")

install(TARGETS opencinema RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
