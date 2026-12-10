# SPDX-FileCopyrightText: 2026 Orcinus contributors
#
# SPDX-License-Identifier: GPL-2.0-or-later

# The Orcinus plugin API, liborcinusplugins (#35, plan .privatedoc/plugin-api-plan.md).
#
# Not stable yet: plugins must define ORCINUS_PLUGIN_API_UNSTABLE, and the host accepts only the
# exact API version they were built against. Headers and the CMake package are installed only with
# WHALE_INSTALL_PLUGIN_SDK, for plugins developed outside this tree (e.g. orcinus-git).

# Exact version of the plugin API. Plugins must be built against the same value.
set(WHALE_VIEW_API_VERSION 10)
set(WHALE_VIEW_API_VERSION ${WHALE_VIEW_API_VERSION} PARENT_SCOPE)

add_library(orcinusplugins SHARED)
add_library(Orcinus::Plugins ALIAS orcinusplugins)

target_sources(orcinusplugins PRIVATE
    orcinus/fileoperations.cpp
    orcinus/itemlist.cpp
    orcinus/previewprovider.cpp
    orcinus/selection.cpp
    orcinus/treenode.cpp
    orcinus/treescanner.cpp
    orcinus/view.cpp
    orcinus/viewcontext.cpp
    orcinus/viewplugin.cpp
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
    VERSION ${WHALE_VIEW_API_VERSION}.0.0
    SOVERSION ${WHALE_VIEW_API_VERSION}
)

ecm_generate_headers(OrcinusPlugins_CamelCase_HEADERS
    HEADER_NAMES
        FileOperations
        ItemList
        PreviewProvider
        Selection
        TreeNode
        TreeScanner
        View
        ViewCapabilities
        ViewContext
        ViewPlugin
    PREFIX Orcinus
    RELATIVE orcinus
    REQUIRED_HEADERS OrcinusPlugins_HEADERS
)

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

    set(ORCINUS_PLUGINS_CMAKE_DIR "${KDE_INSTALL_CMAKEPACKAGEDIR}/OrcinusPlugins")
    configure_package_config_file(OrcinusPluginsConfig.cmake.in
        ${CMAKE_CURRENT_BINARY_DIR}/OrcinusPluginsConfig.cmake
        INSTALL_DESTINATION ${ORCINUS_PLUGINS_CMAKE_DIR}
    )
    # Unstable: only the exact version fits.
    write_basic_package_version_file(${CMAKE_CURRENT_BINARY_DIR}/OrcinusPluginsConfigVersion.cmake
        VERSION ${WHALE_VIEW_API_VERSION}
        COMPATIBILITY ExactVersion
    )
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
