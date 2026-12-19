# SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
# SPDX-License-Identifier: GPL-3.0-or-later

# In-memory fakes implementing the real core interfaces.
qt_add_library(ol_test_fakes STATIC
    fakes/fake_player_backend.h fakes/fake_player_backend.cpp
    fakes/fake_subtitle_engine.h fakes/fake_subtitle_engine.cpp
    fakes/fake_power_inhibitor.h
    fakes/fake_release_feed.h
    fakes/fake_taskbar_recent.h
    fakes/fake_update_installer.h
    fakes/fake_thumbnailer.h
)
target_include_directories(ol_test_fakes PUBLIC fakes)
target_link_libraries(ol_test_fakes PUBLIC ol_core)

function(ol_add_test name source)
    qt_add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE Qt6::Test ${ARGN})
    add_test(NAME ${name} COMMAND ${name})
endfunction()

# Unit: core and view-models with fakes.
ol_add_test(tst_player_state unit/tst_player_state.cpp ol_core)
ol_add_test(tst_player_vm unit/tst_player_vm.cpp ol_ui_vm ol_test_fakes)
ol_add_test(tst_action_registry unit/tst_action_registry.cpp ol_core)
ol_add_test(tst_keymap unit/tst_keymap.cpp ol_core)
ol_add_test(tst_keymap_service unit/tst_keymap_service.cpp ol_core)
ol_add_test(tst_playback_actions unit/tst_playback_actions.cpp ol_core ol_test_fakes)
ol_add_test(tst_frame_capture unit/tst_frame_capture.cpp ol_core ol_test_fakes)
ol_add_test(tst_thumbnail_service unit/tst_thumbnail_service.cpp ol_core ol_test_fakes)
ol_add_test(tst_picture_controls unit/tst_picture_controls.cpp ol_core ol_test_fakes)
ol_add_test(tst_ui_vm unit/tst_ui_vm.cpp ol_ui_vm)
# Searches the compiled translations the app embeds.
ol_add_test(tst_settings_vm unit/tst_settings_vm.cpp ol_ui_vm)
target_compile_definitions(tst_settings_vm PRIVATE QM_DIR="${CMAKE_BINARY_DIR}/src/app")
add_dependencies(tst_settings_vm openlumiere)
ol_add_test(tst_media_identifier unit/tst_media_identifier.cpp ol_core)
ol_add_test(tst_history_store unit/tst_history_store.cpp ol_core)
ol_add_test(tst_last_session unit/tst_last_session.cpp ol_core)
ol_add_test(tst_resume_service unit/tst_resume_service.cpp ol_core ol_test_fakes)
ol_add_test(tst_folder_playlist unit/tst_folder_playlist.cpp ol_core ol_test_fakes)
ol_add_test(tst_sleep_guard unit/tst_sleep_guard.cpp ol_core ol_test_fakes)
ol_add_test(tst_app_version unit/tst_app_version.cpp ol_core)
ol_add_test(tst_update_checker unit/tst_update_checker.cpp ol_core ol_test_fakes)
ol_add_test(tst_recent_files unit/tst_recent_files.cpp ol_core ol_test_fakes)
ol_add_test(tst_launch_request unit/tst_launch_request.cpp ol_core)
ol_add_test(tst_single_window unit/tst_single_window.cpp ol_platform)
ol_add_test(tst_subtitle_service unit/tst_subtitle_service.cpp ol_core ol_test_fakes)
ol_add_test(tst_settings unit/tst_settings.cpp ol_core ol_test_fakes)

ol_add_test(tst_json_rpc_peer unit/tst_json_rpc_peer.cpp ol_rpc)

# Stand-in for the SubHunter engine (same protocol), for EngineClient tests.
qt_add_executable(fake_engine fake_engine/fake_engine.cpp)
target_link_libraries(fake_engine PRIVATE Qt6::Core)
ol_add_test(tst_engine_client integration/tst_engine_client.cpp ol_rpc)
add_dependencies(tst_engine_client fake_engine)
target_compile_definitions(tst_engine_client PRIVATE FAKE_ENGINE_PATH="$<TARGET_FILE:fake_engine>")

# Integration: real libmpv, headless.
ol_add_test(tst_mpv_backend integration/tst_mpv_backend.cpp ol_backend_mpv)
ol_add_test(tst_mpv_thumbnailer integration/tst_mpv_thumbnailer.cpp ol_backend_mpv)
set_tests_properties(tst_mpv_backend PROPERTIES TIMEOUT 120)
ol_add_test(tst_media_suite integration/tst_media_suite.cpp ol_backend_mpv)
set_tests_properties(tst_media_suite PROPERTIES TIMEOUT 600)

# QML components over the real view-models and the fake backend. Offscreen,
# no display needed.
qt_add_executable(tst_qml qml/tst_qml.cpp ${PROJECT_SOURCE_DIR}/src/app/open_popups.cpp)
target_include_directories(tst_qml PRIVATE ${PROJECT_SOURCE_DIR}/src/app)
target_link_libraries(tst_qml PRIVATE
    Qt6::QuickTest Qt6::Qml Qt6::Quick
    ol_test_fakes
    ol_backend_mpv ol_backend_mpvplugin
    ol_ui_vm ol_ui_vmplugin
    ol_ui_qml ol_ui_qmlplugin
)
target_compile_definitions(tst_qml PRIVATE QUICK_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/qml"
                                           QM_DIR="${CMAKE_BINARY_DIR}/src/app")
add_dependencies(tst_qml openlumiere)
add_test(NAME tst_qml COMMAND tst_qml)
set_tests_properties(tst_qml PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# By hand: one Flatpak self-update through the portal (see the file).
if(UNIX AND NOT APPLE)
    qt_add_executable(flatpak_update manual/flatpak_update.cpp)
    target_link_libraries(flatpak_update PRIVATE ol_platform)
endif()
