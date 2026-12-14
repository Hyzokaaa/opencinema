# SPDX-FileCopyrightText: 2026 The OpenCinema Authors
# SPDX-License-Identifier: GPL-3.0-or-later

# Composition root: the only target that links every layer.
qt_add_executable(opencinema
    main.cpp
    logging.h logging.cpp
    data_paths.h data_paths.cpp
    self_test.h self_test.cpp
)

target_link_libraries(opencinema PRIVATE
    Qt6::Gui Qt6::Qml Qt6::Quick
    oc_core
    oc_rpc
    oc_backend_mpv oc_backend_mpvplugin
    oc_ui_vm oc_ui_vmplugin
    oc_ui_qml oc_ui_qmlplugin
)

target_compile_definitions(opencinema PRIVATE OC_VERSION="${PROJECT_VERSION}")

# Windows: no console window behind the player (main.cpp reattaches to the
# parent terminal when there is one).
set_target_properties(opencinema PROPERTIES WIN32_EXECUTABLE TRUE)

install(TARGETS opencinema RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
