# SPDX-FileCopyrightText: 2026 Orcinus contributors
#
# SPDX-License-Identifier: GPL-2.0-or-later

# Builds the example plugin in SOURCE_DIR against the OrcinusPlugins package in PACKAGE_DIR, as a
# project of its own, and checks that its metadata names API_VERSION.
file(REMOVE_RECURSE ${BUILD_DIR})
execute_process(
    COMMAND ${CMAKE_COMMAND} -S ${SOURCE_DIR} -B ${BUILD_DIR} -G ${GENERATOR}
        -DCMAKE_CXX_COMPILER=${CXX_COMPILER}
        -DOrcinusPlugins_DIR=${PACKAGE_DIR}
        "-DCMAKE_PREFIX_PATH=${PREFIX_PATH}"
    RESULT_VARIABLE result
)
if(NOT result EQUAL 0)
    message(FATAL_ERROR "Configuring the example plugin failed")
endif()
execute_process(COMMAND ${CMAKE_COMMAND} --build ${BUILD_DIR} RESULT_VARIABLE result)
if(NOT result EQUAL 0)
    message(FATAL_ERROR "Building the example plugin failed")
endif()
file(READ ${BUILD_DIR}/orcinus_helloview.json metadata)
if(NOT metadata MATCHES "\"X-Orcinus-PluginApi\": \"${API_VERSION}\"")
    message(FATAL_ERROR "The example plugin does not name API version ${API_VERSION}:\n${metadata}")
endif()
