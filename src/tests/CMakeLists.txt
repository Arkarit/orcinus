# SPDX-FileCopyrightText: 2007-2025 KDE Contributors
#
# SPDX-License-Identifier: GPL-2.0-or-later

set( EXECUTABLE_OUTPUT_PATH ${CMAKE_CURRENT_BINARY_DIR} )

find_package(Qt6Test CONFIG REQUIRED)
include(ECMAddTests)

add_test(
    NAME whale_identity_regressions
    COMMAND ${CMAKE_COMMAND}
        -DSOURCE_DIR=${PROJECT_SOURCE_DIR}/src
        -P ${PROJECT_SOURCE_DIR}/cmake/WhaleIdentityTest.cmake
)

# KItemSetTest
ecm_add_test(kitemsettest.cpp LINK_LIBRARIES dolphinprivate Qt6::Test)

# KItemRangeTest
ecm_add_test(kitemrangetest.cpp LINK_LIBRARIES dolphinprivate Qt6::Test)

# PreviewJobTimeoutGuardTest
ecm_add_test(previewjobtimeoutguardtest.cpp LINK_LIBRARIES dolphinprivate Qt6::Test KF6::KIOGui)

# KItemListSmoothScrollerTest
ecm_add_test(kitemlistsmoothscrollertest.cpp LINK_LIBRARIES dolphinprivate Qt6::Test)


# KItemListContainerTest
ecm_add_test(kitemlistcontainertest.cpp testdir.cpp
TEST_NAME kitemlistcontainertest
LINK_LIBRARIES dolphinprivate Qt6::Test)

# KItemListSelectionManagerTest
ecm_add_test(kitemlistselectionmanagertest.cpp LINK_LIBRARIES dolphinprivate Qt6::Test)

# KItemListControllerTest
ecm_add_test(kitemlistcontrollertest.cpp testdir.cpp
TEST_NAME kitemlistcontrollertest
LINK_LIBRARIES dolphinprivate Qt6::Test)

# KItemListControllerExpandTest
ecm_add_test(kitemlistcontrollerexpandtest.cpp testdir.cpp
TEST_NAME kitemlistcontrollerexpandtest
LINK_LIBRARIES dolphinprivate Qt6::Test)

# KStandardItemListWidgetTest
ecm_add_test(kstandarditemlistwidgettest.cpp testdir.cpp
TEST_NAME kstandarditemlistwidgettest
LINK_LIBRARIES dolphinprivate Qt6::Test)

# KFileItemListViewTest
ecm_add_test(kfileitemlistviewtest.cpp testdir.cpp
TEST_NAME kfileitemlistviewtest
LINK_LIBRARIES dolphinprivate Qt6::Test)

# KFileItemModelRolesUpdaterTest
ecm_add_test(kfileitemmodelrolesupdatertest.cpp testdir.cpp
TEST_NAME kfileitemmodelrolesupdatertest
LINK_LIBRARIES dolphinprivate Qt6::Test)

# DolphinItemListViewTest
ecm_add_test(dolphinitemlistviewtest.cpp testdir.cpp
TEST_NAME dolphinitemlistviewtest
LINK_LIBRARIES dolphinprivate Qt6::Test)

# ViewSettingsTabTest (Whale: information density, ID2)
ecm_add_test(viewsettingstabtest.cpp
TEST_NAME viewsettingstabtest
LINK_LIBRARIES dolphinprivate dolphinstatic Qt6::Test)

# DolphinViewTest
ecm_add_test(dolphinviewtest.cpp testdir.cpp
TEST_NAME dolphinviewtest
LINK_LIBRARIES dolphinprivate dolphinstatic Qt6::Test)

# DolphinTabPageTest
ecm_add_test(dolphintabpagetest.cpp testdir.cpp
TEST_NAME dolphintabpagetest
LINK_LIBRARIES dolphinprivate dolphinstatic Qt6::Test)

# KItemListRoleEditorTest
ecm_add_test(kitemlistroleeditortest.cpp
TEST_NAME kitemlistroleeditortest
LINK_LIBRARIES dolphinprivate Qt6::Test)

# MountPointObserverTest
ecm_add_test(mountpointobservertest.cpp
TEST_NAME mountpointobservertest
LINK_LIBRARIES dolphinprivate dolphinstatic Qt6::Test)

# VersionControlObserverTest
ecm_add_test(versioncontrolobservertest.cpp testdir.cpp
TEST_NAME versioncontrolobservertest
LINK_LIBRARIES dolphinprivate dolphinvcs Qt6::Test)

# SyntheticExecutableBitsTest
ecm_add_test(syntheticexecutablebitstest.cpp
TEST_NAME syntheticexecutablebitstest
LINK_LIBRARIES dolphinprivate KF6::KIOCore Qt6::Test)

# KFileItemModelTest
ecm_add_test(kfileitemmodeltest.cpp testdir.cpp
TEST_NAME kfileitemmodeltest
LINK_LIBRARIES dolphinprivate dolphinstatic Qt6::Test)

# KFileItemModelBenchmark, not run automatically with `ctest` or `make test`
add_executable(kfileitemmodelbenchmark kfileitemmodelbenchmark.cpp testdir.cpp)
target_link_libraries(kfileitemmodelbenchmark dolphinprivate Qt6::Test)

# FileNameHighlightingBenchmark, not run automatically with `ctest` or `make test`
add_executable(filenamehighlightingbenchmark filenamehighlightingbenchmark.cpp testdir.cpp)
target_link_libraries(filenamehighlightingbenchmark dolphinprivate Qt6::Test)

# KItemListKeyboardSearchManagerTest
ecm_add_test(kitemlistkeyboardsearchmanagertest.cpp LINK_LIBRARIES dolphinprivate Qt6::Test)

# DolphinSearchBar
if (HAVE_BALOO)
    ecm_add_test(dolphinsearchbartest.cpp
    TEST_NAME dolphinsearchbartest
    LINK_LIBRARIES dolphinprivate dolphinstatic Qt6::Test)
endif()

# DolphinQuery
if (HAVE_BALOO)
    ecm_add_test(dolphinquerytest.cpp
    TEST_NAME dolphinquerytest
    LINK_LIBRARIES dolphinprivate dolphinstatic Qt6::Test)
endif()

# ViewPropertiesTest
ecm_add_test(viewpropertiestest.cpp testdir.cpp
TEST_NAME viewpropertiestest
LINK_LIBRARIES dolphinprivate dolphinstatic Qt6::Test KF6::FileMetaData)

# DolphinMainWindowTest (requires a real window desktop; not reliable on Windows CI)
if(NOT WIN32)
    ecm_add_test(dolphinmainwindowtest.cpp testdir.cpp ${CMAKE_SOURCE_DIR}/src/dolphin.qrc
    TEST_NAME dolphinmainwindowtest
    LINK_LIBRARIES dolphinprivate dolphinstatic Qt6::Test)
endif()

# DolphinColumnsViewTest
ecm_add_test(dolphincolumnsviewtest.cpp testdir.cpp
TEST_NAME dolphincolumnsviewtest
LINK_LIBRARIES dolphinprivate dolphinstatic Qt6::Test)

# DolphinViewContainerTest
ecm_add_test(dolphinviewcontainertest.cpp testdir.cpp
TEST_NAME dolphinviewcontainertest
LINK_LIBRARIES dolphinprivate dolphinstatic Qt6::Test)
# A drag runs its own event loop on the minimal platform. The offscreen platform ends it at once.
set_tests_properties(dolphinviewcontainertest PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=minimal")

# DragAndDropHelperTest
ecm_add_test(draganddrophelpertest.cpp LINK_LIBRARIES dolphinprivate Qt6::Test)

# ExpansionTintSettingsTest
ecm_add_test(expansiontintsettingstest.cpp LINK_LIBRARIES dolphinprivate Qt6::Test)

# FileNameHighlighterTest
ecm_add_test(filenamehighlightertest.cpp LINK_LIBRARIES dolphinprivate Qt6::Test)

# FileNameHighlightingSettingsTest
ecm_add_test(filenamehighlightingsettingstest.cpp LINK_LIBRARIES dolphinprivate Qt6::Test)

# FileNameHighlightingViewTest
ecm_add_test(filenamehighlightingviewtest.cpp testdir.cpp
TEST_NAME filenamehighlightingviewtest
LINK_LIBRARIES dolphinprivate Qt6::Test)

# FileNameHighlightingTabTest
ecm_add_test(filenamehighlightingtabtest.cpp
TEST_NAME filenamehighlightingtabtest
LINK_LIBRARIES dolphinprivate dolphinstatic Qt6::Test)

# ServiceMenuShortcutManagerTest (depends on the KIO service-menu shortcut API)
if(KF6KIO_VERSION VERSION_GREATER_EQUAL "6.24.0")
    ecm_add_test(servicemenushortcutmanagertest.cpp LINK_LIBRARIES dolphinprivate dolphinstatic Qt6::Test)
endif()

# Lint: forbid bare QTest::qWait() in test sources without an // UNAVOIDABLE: justification.
# Every unavoidable delay must carry a comment explaining why no signal-based wait is possible.
# Requires bash; not run on Windows.
if(NOT WIN32)
add_test(
    NAME no_bare_qwait_in_tests
    COMMAND bash -c
        "result=\$(grep -rn 'qWait(' '${CMAKE_CURRENT_SOURCE_DIR}' --include='*.cpp' | grep -v '//.*UNAVOIDABLE:'); \
         if [ -n \"\$result\" ]; then \
             echo ''; \
             echo 'LINT FAILURE: bare QTest::qWait(N) found in test sources.'; \
             echo ''; \
             echo 'Why this is forbidden:'; \
             echo '  qWait(N) is a fixed-time sleep. On slow CI machines the delay may be'; \
             echo '  too short, causing sporadic failures unrelated to the code under test.'; \
             echo ''; \
             echo 'How to fix it:'; \
             echo '  Replace with a signal-based wait:'; \
             echo '    QTRY_COMPARE(someValue, expected);          // polls up to 5 s'; \
             echo '    QTRY_VERIFY(someCondition);                 // polls up to 5 s'; \
             echo '    QVERIFY(signalSpy.wait(5000));              // waits for a signal'; \
             echo '    QVERIFY(QTest::qWaitFor([&]{ ... }, 5000)); // waits for a lambda'; \
             echo ''; \
             echo '  If no signal or pollable condition exists, add // UNAVOIDABLE: <reason>'; \
             echo '  on the same line to suppress this check and document why.'; \
             echo ''; \
             echo 'Offending lines:'; \
             echo \"\$result\"; \
             exit 1; \
         fi"
)
endif()

# Smoke test: launch Dolphin, verify it starts without crashing, then quit.
if(NOT WIN32)
    add_test(NAME dolphin_smoketest COMMAND "$<TARGET_FILE:dolphin>" --self-test)
    # Whale: the real application is not in QStandardPaths' test mode, so it gets a profile of its
    # own; otherwise it saves its settings and window state into the developer's configuration.
    set(whale_smoketest_profile "${CMAKE_CURRENT_BINARY_DIR}/smoketest-profile")
    set_tests_properties(dolphin_smoketest PROPERTIES TIMEOUT 30 ENVIRONMENT
        "XDG_CONFIG_HOME=${whale_smoketest_profile}/config;XDG_DATA_HOME=${whale_smoketest_profile}/data;XDG_CACHE_HOME=${whale_smoketest_profile}/cache;XDG_STATE_HOME=${whale_smoketest_profile}/state")
endif()

# PlacesPanelTest
ecm_add_test(placespaneltest.cpp
    TEST_NAME placespaneltest
    LINK_LIBRARIES dolphinprivate dolphinstatic Qt6::Test)

# FoldersPanelTest
ecm_add_test(folderspaneltest.cpp testdir.cpp
    TEST_NAME folderspaneltest
    LINK_LIBRARIES dolphinprivate dolphinstatic Qt6::Test)

# The information panel is built only where Baloo is, and so are the tests of it.
if(HAVE_BALOO)
    # PixmapViewerTest
    ecm_add_test(pixmapviewertest.cpp
        TEST_NAME pixmapviewertest
        LINK_LIBRARIES dolphinprivate dolphinstatic Qt6::Test)

    # InformationPanelContentTest
    ecm_add_test(informationpanelcontenttest.cpp
        TEST_NAME informationpanelcontenttest
        LINK_LIBRARIES dolphinprivate dolphinstatic Qt6::Test)
endif()

# The test uses XDG_DATA_HOME, while Qt uses the native data directory on macOS.
if(TARGET servicemenuinstaller AND NOT APPLE)
    ecm_add_test(servicemenuinstallertest.cpp LINK_LIBRARIES Qt6::Test)
    target_compile_definitions(servicemenuinstallertest PRIVATE
        CMAKE_COMMAND_PATH="${CMAKE_COMMAND}"
        SERVICEMENUINSTALLER_PATH="$<TARGET_FILE:servicemenuinstaller>"
    )
    add_dependencies(servicemenuinstallertest servicemenuinstaller)
endif()

# MoveToNewFolderItemActionTest
ecm_add_test(movetonewfolderitemactiontest.cpp ../itemactions/movetonewfolderitemaction.cpp
TEST_NAME movetonewfolderitemactiontest
LINK_LIBRARIES Qt6::Test KF6::I18n KF6::KIOCore KF6::KIOWidgets KF6::KIOFileWidgets)

# The Windows CI has no desktop, so a window of the windows platform is never exposed there.
if(WIN32)
    set_property(TEST dolphinitemlistviewtest dolphinviewtest kitemlistroleeditortest folderspaneltest dolphincolumnsviewtest
        APPEND PROPERTY ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
