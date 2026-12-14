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

# Translations (i18n/*.ts, kept up to date by scripts/update-translations.py),
# compiled and embedded under :/i18n.
file(GLOB OC_TS_FILES "${PROJECT_SOURCE_DIR}/i18n/*.ts")
qt_add_lrelease(TS_FILES ${OC_TS_FILES} QM_FILES_OUTPUT_VARIABLE OC_QM_FILES)
qt_add_resources(opencinema translations PREFIX /i18n BASE ${CMAKE_CURRENT_BINARY_DIR} FILES ${OC_QM_FILES})

# Windows: no console window behind the player (main.cpp reattaches to the
# parent terminal when there is one).
set_target_properties(opencinema PROPERTIES WIN32_EXECUTABLE TRUE)

# macOS: an .app bundle (macdeployqt turns it into the dmg in CI).
set_target_properties(opencinema PROPERTIES
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_BUNDLE_NAME OpenCinema
    MACOSX_BUNDLE_GUI_IDENTIFIER io.github.hyzokaaa.OpenCinema
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION})
if(APPLE)
    set_target_properties(opencinema PROPERTIES OUTPUT_NAME OpenCinema)
endif()

install(TARGETS opencinema RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} BUNDLE DESTINATION .)
