# SPDX-FileCopyrightText: 2026 Orcinus contributors
#
# SPDX-License-Identifier: GPL-2.0-or-later

# The Orcinus plugin API, liborcinusplugins (#35, plan .privatedoc/plugin-api-plan.md).
#
# Not stable yet: plugins must define ORCINUS_PLUGIN_API_UNSTABLE, and the host accepts only the
# exact API version they were built against (version 0.N). Headers and the CMake package are installed only with
# WHALE_INSTALL_PLUGIN_SDK, for plugins developed outside this tree (e.g. orcinus-git).

# Version of the plugin API, major.minor (D6). While the major version is 0 (preview, D7), the API
# may change with any release and plugins must be built against exactly this version; every
# change raises the minor version. From 1.0 on, a plugin loads if the major versions are equal
# and its minor version is not newer than this one.
set(ORCINUS_PLUGIN_API_VERSION_MAJOR 0)
set(ORCINUS_PLUGIN_API_VERSION_MINOR 5)
set(ORCINUS_PLUGIN_API_VERSION "${ORCINUS_PLUGIN_API_VERSION_MAJOR}.${ORCINUS_PLUGIN_API_VERSION_MINOR}")
set(ORCINUS_PLUGIN_API_VERSION ${ORCINUS_PLUGIN_API_VERSION} PARENT_SCOPE)

add_library(orcinusplugins SHARED)
add_library(Orcinus::Plugins ALIAS orcinusplugins)

target_sources(orcinusplugins PRIVATE
    orcinus/aitool.cpp
    orcinus/fileoperations.cpp
    orcinus/itemlist.cpp
    orcinus/panel.cpp
    orcinus/panelinfo.cpp
    orcinus/previewprovider.cpp
    orcinus/selection.cpp
    orcinus/settingspage.cpp
    orcinus/treenode.cpp
    orcinus/treescanner.cpp
    orcinus/view.cpp
    orcinus/viewcontext.cpp
    orcinus/viewplugin.cpp
    orcinus/windowcontext.cpp
    orcinus/windowextension.cpp
    orcinus/windowplugin.cpp
)

configure_file(orcinus/version.h.in ${CMAKE_CURRENT_BINARY_DIR}/orcinus/version.h @ONLY)

set(ORCINUS_PLUGIN_API_GUARD "
#ifndef ORCINUS_PLUGIN_API_UNSTABLE
#error \"The Orcinus plugin API is not stable yet and may change with every Orcinus release. Define ORCINUS_PLUGIN_API_UNSTABLE to use it anyway.\"
#endif
")
generate_export_header(orcinusplugins
    BASE_NAME orcinusplugins
    EXPORT_FILE_NAME ${CMAKE_CURRENT_BINARY_DIR}/orcinus/orcinusplugins_export.h
    CUSTOM_CONTENT_FROM_VARIABLE ORCINUS_PLUGIN_API_GUARD
)

target_include_directories(orcinusplugins PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR};${CMAKE_CURRENT_BINARY_DIR}>"
    "$<INSTALL_INTERFACE:${KDE_INSTALL_INCLUDEDIR}/Orcinus>"
)
# The code of this tree is built against this very API version.
target_compile_definitions(orcinusplugins PUBLIC "$<BUILD_INTERFACE:ORCINUS_PLUGIN_API_UNSTABLE>")

# The API may only depend on Qt and KDE Frameworks, never on Orcinus/Dolphin internals.
target_link_libraries(orcinusplugins PUBLIC
    Qt6::Widgets
    KF6::KIOCore
)

set_target_properties(orcinusplugins PROPERTIES
    OUTPUT_NAME ${WHALE_COMPONENT}plugins
    EXPORT_NAME Plugins
    VERSION ${ORCINUS_PLUGIN_API_VERSION}.0
    SOVERSION ${ORCINUS_PLUGIN_API_VERSION_MAJOR}
)

ecm_generate_headers(OrcinusPlugins_CamelCase_HEADERS
    HEADER_NAMES
        AiTool
        FileOperations
        ItemList
        Panel
        PanelInfo
        PreviewProvider
        Selection
        SettingsPage
        TreeNode
        TreeScanner
        View
        ViewCapabilities
        ViewContext
        ViewPlugin
        WindowContext
        WindowExtension
        WindowPlugin
    PREFIX Orcinus
    RELATIVE orcinus
    REQUIRED_HEADERS OrcinusPlugins_HEADERS
)

# The CMake package. The build tree has one as well (only Orcinus::Plugins), for the test that
# builds the example plugin like an external one.
set(ORCINUS_PLUGINS_CMAKE_DIR "${KDE_INSTALL_CMAKEPACKAGEDIR}/OrcinusPlugins")
configure_package_config_file(OrcinusPluginsConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/OrcinusPluginsConfig.cmake
    INSTALL_DESTINATION ${ORCINUS_PLUGINS_CMAKE_DIR}
)
# In the preview only the exact version fits, later the same major version.
if(ORCINUS_PLUGIN_API_VERSION_MAJOR EQUAL 0)
    set(compatibility ExactVersion)
else()
    set(compatibility SameMajorVersion)
endif()
write_basic_package_version_file(${CMAKE_CURRENT_BINARY_DIR}/OrcinusPluginsConfigVersion.cmake
    VERSION ${ORCINUS_PLUGIN_API_VERSION}
    COMPATIBILITY ${compatibility}
)
export(TARGETS orcinusplugins NAMESPACE Orcinus:: FILE ${CMAKE_CURRENT_BINARY_DIR}/OrcinusPluginsTargets.cmake)

# The library lives in Orcinus' private library directory (B3); the process that loads a plugin
# has loaded it already.
if(WHALE_INSTALL_PLUGIN_SDK)
    install(TARGETS orcinusplugins EXPORT OrcinusPluginsTargets
        LIBRARY DESTINATION ${WHALE_PRIVATE_LIBDIR}
    )
    install(FILES
        ${OrcinusPlugins_HEADERS}
        ${CMAKE_CURRENT_BINARY_DIR}/orcinus/orcinusplugins_export.h
        ${CMAKE_CURRENT_BINARY_DIR}/orcinus/version.h
        DESTINATION ${KDE_INSTALL_INCLUDEDIR}/Orcinus/orcinus
        COMPONENT Devel
    )
    install(FILES ${OrcinusPlugins_CamelCase_HEADERS} DESTINATION ${KDE_INSTALL_INCLUDEDIR}/Orcinus/Orcinus COMPONENT Devel)

    install(FILES
        ${CMAKE_CURRENT_BINARY_DIR}/OrcinusPluginsConfig.cmake
        ${CMAKE_CURRENT_BINARY_DIR}/OrcinusPluginsConfigVersion.cmake
        DESTINATION ${ORCINUS_PLUGINS_CMAKE_DIR}
        COMPONENT Devel
    )
    install(EXPORT OrcinusPluginsTargets
        DESTINATION ${ORCINUS_PLUGINS_CMAKE_DIR}
        FILE OrcinusPluginsTargets.cmake
        NAMESPACE Orcinus::
        COMPONENT Devel
    )
else()
    install(TARGETS orcinusplugins LIBRARY DESTINATION ${WHALE_PRIVATE_LIBDIR} NAMELINK_SKIP)
endif()

if(BUILD_TESTING)
    # A plugin built outside the tree against the CMake package: the SDK must stay usable.
    add_test(NAME orcinus_plugin_sdk_example
        COMMAND ${CMAKE_COMMAND}
            -DSOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/examples/helloview
            -DBUILD_DIR=${CMAKE_CURRENT_BINARY_DIR}/examples/helloview
            -DPACKAGE_DIR=${CMAKE_CURRENT_BINARY_DIR}
            -DPREFIX_PATH=${CMAKE_PREFIX_PATH}
            -DGENERATOR=${CMAKE_GENERATOR}
            -DCXX_COMPILER=${CMAKE_CXX_COMPILER}
            -DAPI_VERSION=${ORCINUS_PLUGIN_API_VERSION}
            -DPLUGIN_NAME=orcinus_helloview
            -P ${CMAKE_CURRENT_SOURCE_DIR}/examples/buildexample.cmake
    )
    # The same for a window plugin (#35, P3).
    add_test(NAME orcinus_plugin_sdk_example_hellopanel
        COMMAND ${CMAKE_COMMAND}
            -DSOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/examples/hellopanel
            -DBUILD_DIR=${CMAKE_CURRENT_BINARY_DIR}/examples/hellopanel
            -DPACKAGE_DIR=${CMAKE_CURRENT_BINARY_DIR}
            -DPREFIX_PATH=${CMAKE_PREFIX_PATH}
            -DGENERATOR=${CMAKE_GENERATOR}
            -DCXX_COMPILER=${CMAKE_CXX_COMPILER}
            -DAPI_VERSION=${ORCINUS_PLUGIN_API_VERSION}
            -DPLUGIN_NAME=orcinus_hellopanel
            -P ${CMAKE_CURRENT_SOURCE_DIR}/examples/buildexample.cmake
    )
endif()
