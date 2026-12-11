# SPDX-FileCopyrightText: 2026 Orcinus contributors
#
# SPDX-License-Identifier: GPL-2.0-or-later

# Window plugin modules for the tests (#35, P3), in a plugin directory of their own that only the
# tests use; never installed. Three variants of one source: a normal one, one that is disabled
# by default, and one built for a wrong API version.
foreach(variant orcinus_testwindow orcinus_testwindow_off orcinus_testwindow_wrongapi)
    configure_file(${variant}.json.in ${CMAKE_CURRENT_BINARY_DIR}/${variant}/${variant}.json @ONLY)
    add_library(${variant} MODULE testwindowplugin.cpp)
    target_include_directories(${variant} PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/${variant})
    # A combined module (E1): Dolphin's version control plugin API as well.
    target_link_libraries(${variant} PRIVATE orcinusplugins dolphinvcs KF6::CoreAddons KF6::KIOCore Qt6::Widgets)
    # <KVersionControlPlugin> as plugins outside the tree include it (forwarding header in src/).
    target_include_directories(${variant} PRIVATE ${CMAKE_BINARY_DIR}/src ${CMAKE_SOURCE_DIR}/src/views/versioncontrol)
    set_target_properties(${variant} PROPERTIES
        PREFIX ""
        LIBRARY_OUTPUT_DIRECTORY ${WHALE_TEST_WINDOW_PLUGIN_DIR}/orcinus/plugins
        # Each variant has its own moc output.
        AUTOGEN_BUILD_DIR ${CMAKE_CURRENT_BINARY_DIR}/${variant}_autogen)
    list(APPEND test_window_json ${CMAKE_CURRENT_BINARY_DIR}/${variant}/${variant}.json)
endforeach()
set_source_files_properties(testwindowplugin.cpp PROPERTIES OBJECT_DEPENDS "${test_window_json}")
target_compile_definitions(orcinus_testwindow_off PRIVATE TEST_WINDOW_OFF)
target_compile_definitions(orcinus_testwindow_wrongapi PRIVATE TEST_WINDOW_WRONGAPI)
