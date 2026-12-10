# SPDX-FileCopyrightText: 2026 Orcinus contributors
#
# SPDX-License-Identifier: GPL-2.0-or-later

# A minimal Orcinus view plugin, built like a plugin outside the Orcinus tree: against the installed
# CMake package OrcinusPlugins (-DWHALE_INSTALL_PLUGIN_SDK=ON). The test orcinus_plugin_sdk_example
# builds it against the package of the build tree.
cmake_minimum_required(VERSION 3.22)
project(orcinus-hello-view LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(OrcinusPlugins REQUIRED)
find_package(KF6CoreAddons REQUIRED)

# The metadata names the API version the plugin is built against.
configure_file(orcinus_helloview.json.in ${CMAKE_CURRENT_BINARY_DIR}/orcinus_helloview.json @ONLY)

add_library(orcinus_helloview MODULE helloviewplugin.cpp)
# The API is a preview (0.N): the plugin has to say that it knows.
target_compile_definitions(orcinus_helloview PRIVATE ORCINUS_PLUGIN_API_UNSTABLE)
target_include_directories(orcinus_helloview PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(orcinus_helloview PRIVATE Orcinus::Plugins KF6::CoreAddons)
set_target_properties(orcinus_helloview PROPERTIES PREFIX "")
