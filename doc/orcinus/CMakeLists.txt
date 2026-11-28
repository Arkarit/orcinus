# SPDX-FileCopyrightText: 2026 Orcinus contributors
#
# SPDX-License-Identifier: GPL-2.0-or-later

# The Orcinus handbook, help:/orcinus (.privatedoc/handbook-plan.md):
#   orcinus.adoc  → Asciidoctor → DocBook 5
#                 → db5-to-db45.xsl (via meinproc6) → KDE DocBook 4.5
#   index.docbook.in + the above + Dolphin's unchanged ../index.docbook
#   (translations: <lang>/ + KDE's translation of Dolphin's handbook, see below)
#                 → assemble-handbook.cmake → book/index.docbook
#                 → meinproc6 --check --cache (fails on invalid markup and unknown IDs)
# Only included when WHALE_HAVE_HANDBOOK is set by the top-level CMakeLists.txt.

# KDocTools names meinproc6 by its imported target; the assembly script needs the path.
if(TARGET ${KDOCTOOLS_MEINPROC_EXECUTABLE})
    set(meinproc "$<TARGET_FILE:${KDOCTOOLS_MEINPROC_EXECUTABLE}>")
else()
    set(meinproc "${KDOCTOOLS_MEINPROC_EXECUTABLE}")
endif()

# Translations of the handbook: a folder <lang>/ here with the translated chapters
# (<lang>/orcinus.adoc and the files it includes) and frame (<lang>/index.docbook.in). Dolphin's
# chapters come from KDE's translation of Dolphin's handbook in po/<lang>/docs/dolphin/.
set(WHALE_HANDBOOK_TRANSLATIONS de)

file(GLOB orcinus_images CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*.png)
# Both sets of images are installed into the same folder.
foreach(image IN LISTS orcinus_images)
    get_filename_component(name ${image} NAME)
    if(NOT name MATCHES "^orcinus-")
        message(FATAL_ERROR "Handbook image ${name}: Orcinus' images need the prefix orcinus- (no clashes with Dolphin's)")
    endif()
endforeach()
file(GLOB dolphin_images_en CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/../*.png)

find_path(WHALE_KDOCTOOLS_COMMON_DIR kde-default.css
    PATH_SUFFIXES ${KDE_INSTALL_DOCBUNDLEDIR}/en/kdoctools6-common share/doc/HTML/en/kdoctools6-common
    DOC "KDocTools' kdoctools6-common folder (style sheets of the handbook pages)")

# Builds, checks and installs the handbook in one language:
#   LANG       en or a translation
#   SOURCE_DIR the folder with orcinus.adoc and index.docbook.in
#   DOLPHIN    Dolphin's handbook in that language
#   IMAGES     the images installed for that language (translations only need the images
#              that differ: KHelpCenter falls back to the English ones)
#   SUFFIX     appended to the build folders and the HTML target ("" for English)
function(whale_add_handbook)
    cmake_parse_arguments(arg "" "LANG;SOURCE_DIR;DOLPHIN;SUFFIX" "IMAGES" ${ARGN})
    set(parts5 ${CMAKE_CURRENT_BINARY_DIR}/orcinus-parts${arg_SUFFIX}.db5.xml)
    set(parts ${CMAKE_CURRENT_BINARY_DIR}/orcinus-parts${arg_SUFFIX}.docbook)
    set(book_dir ${CMAKE_CURRENT_BINARY_DIR}/book${arg_SUFFIX})
    set(book ${book_dir}/index.docbook)
    set(cache ${book_dir}/index.cache.bz2)
    file(GLOB adoc_files CONFIGURE_DEPENDS ${arg_SOURCE_DIR}/*.adoc)

    add_custom_command(OUTPUT ${parts5}
        COMMAND ${WHALE_ASCIIDOCTOR_EXECUTABLE} --backend docbook5 --failure-level WARN
                --attribute lang=${arg_LANG}
                --out-file ${parts5} ${arg_SOURCE_DIR}/orcinus.adoc
        DEPENDS ${adoc_files}
        COMMENT "Converting the Orcinus handbook parts (${arg_LANG}) to DocBook"
        VERBATIM)

    add_custom_command(OUTPUT ${book} ${parts}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${book_dir}
        COMMAND ${CMAKE_COMMAND}
                -DMEINPROC=${meinproc}
                -DXSL=${CMAKE_CURRENT_SOURCE_DIR}/db5-to-db45.xsl
                -DPARTS5=${parts5}
                -DPARTS=${parts}
                -DFRAME=${arg_SOURCE_DIR}/index.docbook.in
                -DDOLPHIN=${arg_DOLPHIN}
                -DOUTPUT=${book}
                -DVERSION=${WHALE_VERSION}
                -P ${CMAKE_CURRENT_SOURCE_DIR}/assemble-handbook.cmake
        DEPENDS ${parts5}
                ${CMAKE_CURRENT_SOURCE_DIR}/db5-to-db45.xsl
                ${arg_SOURCE_DIR}/index.docbook.in
                ${CMAKE_CURRENT_SOURCE_DIR}/assemble-handbook.cmake
                ${arg_DOLPHIN}
        COMMENT "Assembling the Orcinus handbook (${arg_LANG})"
        VERBATIM)

    add_custom_command(OUTPUT ${cache}
        COMMAND ${KDOCTOOLS_MEINPROC_EXECUTABLE} --check --cache ${cache} ${book}
        DEPENDS ${book} ${KDOCTOOLS_CUSTOMIZATION_DIR}/kde-chunk.xsl
        WORKING_DIRECTORY ${book_dir}
        COMMENT "Checking the Orcinus handbook (${arg_LANG})"
        VERBATIM)

    add_custom_target(orcinus-handbook${arg_SUFFIX} ALL DEPENDS ${cache})

    # The handbook as HTML pages in <build>/doc/orcinus/html<suffix>, readable in a web browser
    # (KDE's style sheets copied next to them, see browser-html.cmake). Not part of "all".
    # KHelpCenter does not use these pages, it reads the cache. Images: English ones first,
    # the translated ones replace them.
    set(html_dir ${CMAKE_CURRENT_BINARY_DIR}/html${arg_SUFFIX})
    add_custom_target(orcinus-handbook-html${arg_SUFFIX}
        COMMAND ${CMAKE_COMMAND} -E rm -rf ${html_dir}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${html_dir}
        COMMAND ${CMAKE_COMMAND} -E chdir ${html_dir} ${meinproc} --check ${book}
        COMMAND ${CMAKE_COMMAND} -E copy ${dolphin_images_en} ${orcinus_images} ${arg_IMAGES} ${html_dir}
        COMMAND ${CMAKE_COMMAND} -DHTML_DIR=${html_dir} -DCOMMON_DIR=${WHALE_KDOCTOOLS_COMMON_DIR}
                -P ${CMAKE_CURRENT_SOURCE_DIR}/browser-html.cmake
        DEPENDS ${cache} ${CMAKE_CURRENT_SOURCE_DIR}/browser-html.cmake
        COMMENT "Writing the Orcinus handbook (${arg_LANG}) as HTML to ${html_dir}"
        VERBATIM)

    install(FILES ${cache} ${book} ${arg_IMAGES}
            DESTINATION ${KDE_INSTALL_DOCBUNDLEDIR}/${arg_LANG}/${WHALE_COMPONENT})
endfunction()

whale_add_handbook(LANG en
    SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}
    DOLPHIN ${CMAKE_CURRENT_SOURCE_DIR}/../index.docbook
    IMAGES ${dolphin_images_en} ${orcinus_images}
    SUFFIX "")

foreach(lang IN LISTS WHALE_HANDBOOK_TRANSLATIONS)
    set(dolphin_translation ${PROJECT_SOURCE_DIR}/po/${lang}/docs/dolphin)
    if(NOT EXISTS ${dolphin_translation}/index.docbook)
        message(STATUS "Orcinus handbook (${lang}): no translation of Dolphin's handbook in ${dolphin_translation}, left out")
        continue()
    endif()
    if(BUILD_TESTING)
        add_test(NAME whale_handbook_translation_${lang}
            COMMAND ${CMAKE_COMMAND} -DSOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR} -DLANG=${lang}
                    -P ${CMAKE_CURRENT_SOURCE_DIR}/check-translations.cmake)
    endif()
    file(GLOB dolphin_images CONFIGURE_DEPENDS ${dolphin_translation}/*.png)
    whale_add_handbook(LANG ${lang}
        SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/${lang}
        DOLPHIN ${dolphin_translation}/index.docbook
        IMAGES ${dolphin_images}
        SUFFIX "-${lang}")
endforeach()
