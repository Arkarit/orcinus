# SPDX-FileCopyrightText: 2026 Orcinus contributors
#
# SPDX-License-Identifier: GPL-2.0-or-later

# Checks that a translation of the Orcinus handbook (<lang>/) is in step with the English
# chapters: the same files, and in each file the same IDs, cross-references and images, in the
# same order. Text changes are not detected; a new or moved section, link or image is.
#   cmake -DSOURCE_DIR=doc/orcinus -DLANG=de -P doc/orcinus/check-translations.cmake

foreach(var SOURCE_DIR LANG)
    if(NOT DEFINED ${var})
        message(FATAL_ERROR "check-translations.cmake: -D${var}=… is missing")
    endif()
endforeach()

set(translation_dir "${SOURCE_DIR}/${LANG}")
file(GLOB english RELATIVE "${SOURCE_DIR}" "${SOURCE_DIR}/*.adoc")
file(GLOB translated RELATIVE "${translation_dir}" "${translation_dir}/*.adoc")
list(SORT english)
list(SORT translated)

set(problems)
if(NOT english STREQUAL translated)
    list(APPEND problems "the files differ: English ${english}, ${LANG} ${translated}")
endif()

function(skeleton file out)
    file(READ "${file}" text)
    # [#id], <<id,…>>, image::name.png – everything a reader can navigate to or see.
    string(REGEX MATCHALL "\\[#[A-Za-z0-9_-]+\\]|<<[A-Za-z0-9_-]+[,>]|image::?[^[ ]+|include::[^[]+" items "${text}")
    set(${out} "${items}" PARENT_SCOPE)
endfunction()

foreach(name IN LISTS english)
    if(NOT EXISTS "${translation_dir}/${name}")
        continue()
    endif()
    skeleton("${SOURCE_DIR}/${name}" english_items)
    skeleton("${translation_dir}/${name}" translated_items)
    if(NOT english_items STREQUAL translated_items)
        list(APPEND problems "${LANG}/${name} is not in step with ${name}:\n    English: ${english_items}\n    ${LANG}: ${translated_items}")
    endif()
endforeach()

if(problems)
    string(JOIN "\n  " text ${problems})
    message(FATAL_ERROR "The ${LANG} handbook is not in step with the English one:\n  ${text}")
endif()
message(STATUS "The ${LANG} handbook is in step with the English one (${english})")
