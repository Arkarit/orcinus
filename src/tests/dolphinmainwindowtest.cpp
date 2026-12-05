/*
 * SPDX-FileCopyrightText: 2017 Elvis Angelaccio <elvis.angelaccio@kde.org>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "dolphinmainwindow.h"
#include "config-dolphin.h"
#include "dolphin_detailsmodesettings.h"
#include "dolphin_generalsettings.h"
#include "dolphinconfigsync.h"
#include "dolphincontextmenu.h"
#include "dolphinnavigatorswidgetaction.h"
#include "dolphinnewfilemenu.h"
#include "dolphinplacesmodelsingleton.h"
#include "dolphintabpage.h"
#include "dolphintabwidget.h"
#include "dolphinurlnavigator.h"
#include "dolphinviewcontainer.h"
#include "global.h"
#include "kitemviews/kfileitemmodel.h"
#include "kitemviews/kfileitemmodelrolesupdater.h"
#include "kitemviews/kitemlistcontainer.h"
#include "kitemviews/kitemlistcontroller.h"
#include "kitemviews/kitemlistselectionmanager.h"
#include "kitemviews/kitemlistwidget.h"
#include "kitemviews/private/kitemlistroleeditor.h"
#include "search/bar.h"
#include "settings/viewmodes/viewmodesettings.h"
#include "settings/viewpropertiesdialog.h"
#include "statusbar/dolphinstatusbar.h"
#include "testdir.h"
#include "views/dolphincolumnpane.h"
#include "views/dolphincolumnsview.h"
#include "views/dolphinitemlistview.h"
#include "views/viewproperties.h"
#include "views/zoomlevelinfo.h"
#include "whaleaichangelog.h"
#include "whaleaipanel.h"
#include "whaleaisettingstools.h"
#include <QScrollBar>
#if HAVE_AI_CANVAS
#include "whaleaicanvasmodel.h"
#include "whaleaicanvaspanel.h"
#include "whaledefaultstyles.h"
#include "whalestylemanager.h"
#endif
#include "whalesplitviewstartup.h"
#include "whalestyles.h"
#include "whaleviewer.h"

#include <KActionCollection>
#include <KActionMenu>
#include <KConfig>
#include <KConfigGui>
#include <KFileItem>
#include <KIO/StatJob>
#include <KMessageWidget>
#include <KProtocolManager>
#include <KRecentFilesAction>
#include <KSharedConfig>
#include <KStandardAction>

#include <QAccessible>
#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QDockWidget>
#include <QDomDocument>
#include <QFileSystemWatcher>
#include <QGuiApplication>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QKeySequence>
#include <QMenuBar>
#include <QPixmap>
#include <QScopeGuard>
#include <QScopedPointer>
#include <QSignalBlocker>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QUrlQuery>
#include <QXmlStreamReader>

#include "testenvironment.h"
#include "testhelpers.h"

#include <set>
#include <unordered_set>

class DolphinMainWindowTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void init();
    void testWhaleRuntimeIdentity();
    void testClipboardChangeBeforeTheFirstView();
    void testViewSettingsMenuOfASecondWindowIsItsOwnPopup();
    void testRecentFolders();
    void testSyncDesktopAndPhoneUi();
    void testClosingTabsWithSearchBoxVisible();
    void testLeavingASearchRestoresTheFolderViewProperties();
    void testOpeningOnASearchUrlUsesTheSearchViewProperties();
    void testActiveViewAfterClosingSplitView_data();
    void testActiveViewAfterClosingSplitView();
    void testMoveSplitViewToTabsKeepsBothFolders_data();
    void testMoveSplitViewToTabsKeepsBothFolders();
    void testEachViewOfASplitViewKeepsItsGlobalStyle_data();
    void testEachViewOfASplitViewKeepsItsGlobalStyle();
    void testMovedViewKeepsItsStyle_data();
    void testMovedViewKeepsItsStyle();
    void testViewsOfOneRoleKeepTheirOwnStyle();
    void testAPlaceWithItsOwnStyleIsLeftForTheOwnStyle();
    void testApplyingSettingsKeepsTheOwnStyle();
    void testThePropertiesDialogShowsTheOwnStyle();
    void testTurningOnOneStyleForAllFoldersReadsIt();
    void testSplitViewAtStartup_data();
    void testSplitViewAtStartup();
    void testSplitViewAtStartupMigration_data();
    void testSplitViewAtStartupMigration();
    void testUpdateWindowTitleAfterClosingSplitView();
    void testUpdateWindowTitleAfterChangingSplitView();
    void testOpenInNewTabTitle();
    void testHandleUrlOpensAFolderInTheView();
    void testNewFileMenuEnabled_data();
    void testNewFileMenuEnabled();
    void testCreateDirectoryFocus_data();
    void testCreateDirectoryFocus();
    void testCreateSubdirectory();
    void testCreateFileAction();
    void testCreateFileActionRequiresWritePermission();
    void testWindowTitle_data();
    void testWindowTitle();
    void testFocusLocationBar();
    void testFocusPlacesPanel();
    void testFocusOtherView();
    void testPlacesPanelWidthResistance();
    void testGoActions();
    void testOpenFiles();
    void testOpenFilesAtStartupInSplitView_data();
    void testOpenFilesAtStartupInSplitView();
    void testDoubleClickViewBackgroundCustomCommand();
    void testOpenFilesInColumns();
    void testAccessibilityTree();
    void testAutoSaveSession();
    void testSavingFewerTabsDropsTheOldEntries();
    void testRestoredTabIsCreatedAtItsUrl();
    void testRestoredSplitTabIsCreatedAtBothUrls();
    void testOlderSessionStillRestoresItsUrls();
    void testInlineRename();
    void testInlineRenameAltTab();
    void testScrollToRenamedItem();
    void testRenameWithoutResortDoesNotScroll();
    void testRenameThatHidesItemDoesNotScroll();
    void testThumbnailAfterRename();
    void testViewModeAfterDynamicView();
    void testActivationAndTabTitleAfterRenameOpeningFolder();
    void testActiveViewAfterTabSwitchWithSplitView();
    void testSplitActionKeepsItsNameWhenSplit();
    void testActiveViewFollowsTheActivatedView();
    void testRestoreStateKeepsTheActiveSplitPane();
    void testFileItemActionsOutliveContextMenu();
    void testAiAgentCommands();
    void testAiWindowTools();
    void testAiSettingsTools();
    void testAiProfileTools();
    void testAiCanvas();
    void testAPlaceOpensAsTheFirstColumn();
    void testAFolderOpenedFromOutsideIsTheFirstColumn();
    void testUpAddsTheParentAsTheFirstColumn();
    void testARestoredTabReopensItsColumns();
    void testARestoredTabReopensItsColumnsWithAModePerFolder();
    void testTheSelectionModeBarFollowsAViewOfAnotherMode();
    void testTheSecondViewOfASplitReportsARedirectionAsTheFirst();
    void testNavigatorButtonsKeepTheRowHeight();
    void cleanupTestCase();

private:
    bool createDirectory(QAction *action, const QString &name);

    QScopedPointer<DolphinMainWindow> m_mainWindow;
    decltype(GeneralSettings::showStatusBar()) m_previousShowStatusBar = {};
    bool m_previousShowZoomSlider = false;
};

namespace
{
/** The urls the session in @p group holds for the tab at @p index. */
QList<QUrl> tabUrls(const KConfigGroup &group, int index)
{
    return group.group(QStringLiteral("Tabs")).group(QString::number(index)).readEntry("Urls", QList<QUrl>());
}
}

void DolphinMainWindowTest::initTestCase()
{
    QCoreApplication::setApplicationName(QStringLiteral(WHALE_COMPONENT));
    QApplication::setApplicationDisplayName(QStringLiteral(WHALE_DISPLAY_NAME));
    QCoreApplication::setOrganizationDomain(QStringLiteral(WHALE_ORG_DOMAIN));
    TestHelpers::disableAnimations();
    TestHelpers::hideJobProgress();
    TestHelpers::openNewWindowsInSingleView();
    // Use fullWidth statusbar during testing, to test out most of the features.
    GeneralSettings *settings = GeneralSettings::self();
    m_previousShowStatusBar = settings->showStatusBar();
    m_previousShowZoomSlider = settings->showZoomSlider();
    settings->setShowStatusBar(GeneralSettings::EnumShowStatusBar::FullWidth);
    settings->setShowZoomSlider(true);
    settings->save();

    // Start from a small, consistent icon and preview size so the zoom-level tests have room to zoom in without clamping at the maximum.
    const int initialIconSize = ZoomLevelInfo::iconSizeForZoomLevel(ZoomLevelInfo::minimumLevel() + 2);
    for (const auto mode : {DolphinView::IconsView, DolphinView::CompactView, DolphinView::DetailsView}) {
        ViewModeSettings modeSettings{mode};
        modeSettings.setIconSize(initialIconSize);
        modeSettings.setPreviewSize(initialIconSize);
        modeSettings.save();
    }

    // to save us from kxmlgui / KLocalized warning
    KLocalizedString::setApplicationDomain(TRANSLATION_DOMAIN);
}

void DolphinMainWindowTest::init()
{
    m_mainWindow.reset(new DolphinMainWindow());
}

void DolphinMainWindowTest::testWhaleRuntimeIdentity()
{
    QCOMPARE(Dolphin::currentInstanceServiceName(), QStringLiteral(WHALE_APP_ID "-%1").arg(QCoreApplication::applicationPid()));
    QCOMPARE(Dolphin::mainWindowDbusPath(), QStringLiteral("/orcinus/Orcinus_1"));
    QCOMPARE(m_mainWindow->dbusName(), Dolphin::mainWindowDbusPath());
}

/**
 * A window that has no view yet (no tab opened) must not crash when the clipboard changes
 * (updatePasteAction() used to dereference the missing view container, issue #2).
 */
void DolphinMainWindowTest::testClipboardChangeBeforeTheFirstView()
{
    QVERIFY(!m_mainWindow->activeViewContainer());
    Q_EMIT QGuiApplication::clipboard()->dataChanged();

    // Once the window gets a view, the paste action is updated as before.
    m_mainWindow->openDirectories({QUrl::fromLocalFile(QDir::homePath())}, false);
    QVERIFY(m_mainWindow->activeViewContainer());
    Q_EMIT QGuiApplication::clipboard()->dataChanged();
    QVERIFY(m_mainWindow->actionCollection()->action(KStandardAction::name(KStandardAction::Paste)));
}

/**
 * The "View Settings" menu of a window created while another one is active must be a popup of
 * its own window, not a child widget of the active one (issue #3).
 */
void DolphinMainWindowTest::testViewSettingsMenuOfASecondWindowIsItsOwnPopup()
{
    m_mainWindow->openDirectories({QUrl::fromLocalFile(QDir::homePath())}, false);
    m_mainWindow->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
    m_mainWindow->QWidget::activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(m_mainWindow.data()));
    QCOMPARE(QApplication::activeWindow(), m_mainWindow.data());

    QScopedPointer<DolphinMainWindow> secondWindow(new DolphinMainWindow());
    for (DolphinMainWindow *window : {m_mainWindow.data(), secondWindow.data()}) {
        auto viewSettings = qobject_cast<KActionMenu *>(window->actionCollection()->action(QStringLiteral("view_settings")));
        QVERIFY(viewSettings);
        QCOMPARE(viewSettings->menu()->windowType(), Qt::Popup);
        QCOMPARE(viewSettings->menu()->parentWidget(), window);
    }
}

/**
 * File > Recent Folders lists the folders visited last, most recent first, keeps them for later
 * windows, goes back to one when it is chosen and can be cleared (issue #22).
 */
void DolphinMainWindowTest::testRecentFolders()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QVERIFY(QDir(dir.path()).mkpath(QStringLiteral("one")));
    QVERIFY(QDir(dir.path()).mkpath(QStringLiteral("two")));
    const QUrl one = QUrl::fromLocalFile(dir.filePath(QStringLiteral("one")));
    const QUrl two = QUrl::fromLocalFile(dir.filePath(QStringLiteral("two")));

    // KRecentFilesAction ignores folders in the temporary directory, where the test folders are.
    const QByteArray tmpDir = qgetenv("TMPDIR");
    qputenv("TMPDIR", "/nonexistent-orcinus-test-tmp");
    const auto restore = qScopeGuard([&tmpDir]() {
        if (tmpDir.isNull()) {
            qunsetenv("TMPDIR");
        } else {
            qputenv("TMPDIR", tmpDir);
        }
        KSharedConfig::openStateConfig()->deleteGroup(QStringLiteral("RecentFolders"));
        KSharedConfig::openStateConfig()->sync();
    });
    KSharedConfig::openStateConfig()->deleteGroup(QStringLiteral("RecentFolders"));
    KSharedConfig::openStateConfig()->sync();

    // A new window reads the (empty) list.
    m_mainWindow.reset(new DolphinMainWindow());
    auto recentFolders = qobject_cast<KRecentFilesAction *>(m_mainWindow->actionCollection()->action(QStringLiteral("whale_recent_folders")));
    QVERIFY(recentFolders);
    QVERIFY(recentFolders->urls().isEmpty());

    // In the File menu, right after "Add to Places".
    m_mainWindow->openDirectories({one}, false);
    m_mainWindow->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
    QMenu *fileMenu = nullptr;
    for (QAction *menuAction : m_mainWindow->menuBar()->actions()) {
        if (menuAction->menu() && menuAction->menu()->objectName() == QLatin1String("file")) {
            fileMenu = menuAction->menu();
        }
    }
    QVERIFY(fileMenu);
    const QList<QAction *> fileActions = fileMenu->actions();
    const int addToPlaces = fileActions.indexOf(m_mainWindow->actionCollection()->action(QStringLiteral("add_to_places")));
    QVERIFY(addToPlaces >= 0);
    QCOMPARE(fileActions.value(addToPlaces + 1), recentFolders);

    // Visited folders, the last one first; search results are left out.
    m_mainWindow->changeUrl(two);
    QTRY_COMPARE(m_mainWindow->activeViewContainer()->url(), two);
    m_mainWindow->changeUrl(QUrl(QStringLiteral("filenamesearch:?search=x&url=") + QString::fromUtf8(QUrl::toPercentEncoding(one.toString()))));
    QCOMPARE(recentFolders->urls().value(0), two);
    QVERIFY(recentFolders->urls().contains(one));
    QCOMPARE(recentFolders->urls().size(), 2);

    // A later window has them as well.
    {
        DolphinMainWindow other;
        auto otherRecent = qobject_cast<KRecentFilesAction *>(other.actionCollection()->action(QStringLiteral("whale_recent_folders")));
        QCOMPARE(otherRecent->urls().size(), 2);
        QCOMPARE(otherRecent->urls().value(0), two);
    }

    // Choosing one goes back to it.
    m_mainWindow->changeUrl(two);
    QTRY_COMPARE(m_mainWindow->activeViewContainer()->url(), two);
    QAction *oneEntry = nullptr;
    for (QAction *entry : recentFolders->actions()) {
        if (entry->data().toUrl() == one || entry->text().contains(one.toLocalFile())) {
            oneEntry = entry;
        }
    }
    QVERIFY(oneEntry);
    oneEntry->trigger();
    QTRY_COMPARE(m_mainWindow->activeViewContainer()->url(), one);
    QTRY_COMPARE(recentFolders->urls().value(0), one);

    // Clearing empties the list for later windows too.
    recentFolders->clear();
    QVERIFY(recentFolders->urls().isEmpty());
    DolphinMainWindow cleared;
    QVERIFY(qobject_cast<KRecentFilesAction *>(cleared.actionCollection()->action(QStringLiteral("whale_recent_folders")))->urls().isEmpty());
}

/**
 * It is too easy to forget that most changes in dolphinui.rc should be mirrored in dolphinuiforphones.rc. This test makes sure that these two files stay
 * mostly identical. Differences between those files need to be explicitly added as exceptions to this test. So if you land here after changing either
 * dolphinui.rc or dolphinuiforphones.rc, then resolve this test failure either by making the exact same change to the other ui.rc file, or by adding the
 * changed object to the `exceptions` variable below.
 */
void DolphinMainWindowTest::testSyncDesktopAndPhoneUi()
{
    std::unordered_set<QString> exceptions{{QStringLiteral("version"), QStringLiteral("ToolBar")}};

    QDomDocument desktopUi;
    QFile desktopUiXmlFile(":/kxmlgui5/orcinus/dolphinui.rc");
    QVERIFY2(desktopUiXmlFile.open(QIODevice::ReadOnly), qPrintable(QStringLiteral("couldn't open %1").arg(desktopUiXmlFile.fileName())));
    desktopUi.setContent(&desktopUiXmlFile);
    desktopUiXmlFile.close();

    QDomDocument phoneUi;
    QFile phoneUiXmlFile(":/kxmlgui5/orcinus/dolphinuiforphones.rc");
    QVERIFY2(phoneUiXmlFile.open(QIODevice::ReadOnly), qPrintable(QStringLiteral("couldn't open %1").arg(phoneUiXmlFile.fileName())));
    phoneUi.setContent(&phoneUiXmlFile);
    phoneUiXmlFile.close();

    QDomElement desktopUiElement = desktopUi.documentElement();
    QDomElement phoneUiElement = phoneUi.documentElement();

    auto nextUiElement = [&exceptions](QDomElement uiElement) -> QDomElement {
        QDomNode nextUiNode{uiElement};
        do {
            // If the current node is an exception, we skip its children as well.
            if (exceptions.count(nextUiNode.nodeName()) == 0) {
                auto firstChild{nextUiNode.firstChild()};
                if (!firstChild.isNull()) {
                    nextUiNode = firstChild;
                    continue;
                }
            }
            auto nextSibling{nextUiNode.nextSibling()};
            if (!nextSibling.isNull()) {
                nextUiNode = nextSibling;
                continue;
            }
            auto parent{nextUiNode.parentNode()};
            while (true) {
                if (parent.isNull()) {
                    return QDomElement();
                }
                auto nextParentSibling{parent.nextSibling()};
                if (!nextParentSibling.isNull()) {
                    nextUiNode = nextParentSibling;
                    break;
                }
                parent = parent.parentNode();
            }
        } while (
            !nextUiNode.isNull()
            && (nextUiNode.toElement().isNull() || exceptions.count(nextUiNode.nodeName()))); // We loop until we either give up finding an element or find one.
        if (nextUiNode.isNull()) {
            return QDomElement();
        }
        return nextUiNode.toElement();
    };

    int totalComparisonsCount{0};
    do {
        QVERIFY2(desktopUiElement.tagName() == phoneUiElement.tagName(),
                 qPrintable(QStringLiteral("Node mismatch: dolphinui.rc/%1::%2 and dolphinuiforphones.rc/%3::%4")
                                .arg(desktopUiElement.parentNode().toElement().tagName(),
                                     desktopUiElement.tagName(),
                                     phoneUiElement.parentNode().toElement().tagName(),
                                     phoneUiElement.tagName())));
        QCOMPARE(desktopUiElement.text(), phoneUiElement.text());
        const auto desktopUiElementAttributes = desktopUiElement.attributes();
        const auto phoneUiElementAttributes = phoneUiElement.attributes();
        for (int i = 0; i < desktopUiElementAttributes.count(); i++) {
            QVERIFY2(phoneUiElementAttributes.count() >= i,
                     qPrintable(QStringLiteral("Attribute mismatch: dolphinui.rc/%1::%2 has more attributes than dolphinuiforphones.rc/%3::%4")
                                    .arg(desktopUiElement.parentNode().toElement().tagName(),
                                         desktopUiElement.tagName(),
                                         phoneUiElement.parentNode().toElement().tagName(),
                                         phoneUiElement.tagName())));
            if (exceptions.count(desktopUiElementAttributes.item(i).nodeName())) {
                continue;
            }
            QCOMPARE(desktopUiElementAttributes.item(i).nodeName(), phoneUiElementAttributes.item(i).nodeName());
            QCOMPARE(desktopUiElementAttributes.item(i).nodeValue(), phoneUiElementAttributes.item(i).nodeValue());
            totalComparisonsCount++;
        }
        QVERIFY2(desktopUiElementAttributes.count() == phoneUiElementAttributes.count(),
                 qPrintable(QStringLiteral("Attribute mismatch: dolphinui.rc/%1::%2 has fewer attributes than dolphinuiforphones.rc/%3::%4. %5 < %6")
                                .arg(desktopUiElement.parentNode().toElement().tagName(),
                                     desktopUiElement.tagName(),
                                     phoneUiElement.parentNode().toElement().tagName(),
                                     phoneUiElement.tagName())
                                .arg(phoneUiElementAttributes.count(), desktopUiElementAttributes.count())));

        desktopUiElement = nextUiElement(desktopUiElement);
        phoneUiElement = nextUiElement(phoneUiElement);
        totalComparisonsCount++;
    } while (!desktopUiElement.isNull() || !phoneUiElement.isNull());
    QVERIFY2(totalComparisonsCount > 200, qPrintable(QStringLiteral("There were only %1 comparisons. Did the test run correctly?").arg(totalComparisonsCount)));
}

// See https://bugs.kde.org/show_bug.cgi?id=379135
void DolphinMainWindowTest::testClosingTabsWithSearchBoxVisible()
{
    m_mainWindow->openDirectories({QUrl::fromLocalFile(QDir::homePath())}, false);
    m_mainWindow->show();
    // Without this call the searchbox doesn't get FocusIn events.
#ifdef Q_OS_WIN
    if (!QTest::qWaitForWindowExposed(m_mainWindow.data())) {
        QSKIP("Window not exposed on Windows, probably running in a headless CI environment.");
    }
#else
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
#endif
    QVERIFY(m_mainWindow->isVisible());

    auto tabWidget = m_mainWindow->findChild<DolphinTabWidget *>("tabWidget");
    QVERIFY(tabWidget);

    // Show search box on first tab.
    tabWidget->currentTabPage()->activeViewContainer()->setSearchBarVisible(true);

    tabWidget->openNewActivatedTab(QUrl::fromLocalFile(QDir::homePath()));
    QCOMPARE(tabWidget->count(), 2);

    // Triggers the crash in bug #379135.
    tabWidget->closeTab();
    QCOMPARE(tabWidget->count(), 1);
}

// A search reads and writes its own view properties, under "search". Only the search bar put the
// view back on the folder's, so leaving a search by navigating left every later folder displayed
// and saved with the properties of the search. See bug 526398.
void DolphinMainWindowTest::testLeavingASearchRestoresTheFolderViewProperties()
{
    TestDir dir;
    dir.createDir("folder");
    const QUrl folderUrl = dir.url();

    m_mainWindow->openDirectories({folderUrl}, false);
    auto tabWidget = m_mainWindow->findChild<DolphinTabWidget *>("tabWidget");
    QVERIFY(tabWidget);
    auto *container = tabWidget->currentTabPage()->activeViewContainer();
    QVERIFY(container);
    QCOMPARE(container->view()->viewPropertiesContext(), QString());

    QUrl searchUrl;
    searchUrl.setScheme(QStringLiteral("filenamesearch"));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("search"), QStringLiteral("folder"));
    query.addQueryItem(QStringLiteral("url"), folderUrl.toString());
    searchUrl.setQuery(query);
    if (!KProtocolManager::supportsListing(searchUrl)) {
        QSKIP("The filenamesearch worker is not installed, so the view never opens the search url.");
    }

    // Run a search the way the search bar does.
    container->setSearchBarVisible(true);
    auto *searchBar = container->findChild<Search::Bar *>();
    QVERIFY(searchBar);
    QVERIFY(QMetaObject::invokeMethod(searchBar, "urlChangeRequested", Qt::DirectConnection, Q_ARG(QUrl, searchUrl)));
    QTRY_COMPARE(container->view()->viewPropertiesContext(), QStringLiteral("search"));

    // Leave it the way the reporter did, with the shortcut rather than the search bar.
    m_mainWindow->actionCollection()->action(KStandardAction::name(KStandardAction::Back))->trigger();

    QTRY_COMPARE(container->url(), folderUrl);
    QCOMPARE(container->view()->viewPropertiesContext(), QString());
}

// A tab opened straight onto a search url, as session restore does, shows a search before any
// navigation has happened.
void DolphinMainWindowTest::testOpeningOnASearchUrlUsesTheSearchViewProperties()
{
    TestDir dir;
    dir.createDir("folder");

    QUrl searchUrl;
    searchUrl.setScheme(QStringLiteral("filenamesearch"));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("search"), QStringLiteral("folder"));
    query.addQueryItem(QStringLiteral("url"), dir.url().toString());
    searchUrl.setQuery(query);
    if (!KProtocolManager::supportsListing(searchUrl)) {
        QSKIP("The filenamesearch worker is not installed, so the view never opens the search url.");
    }

    m_mainWindow->openDirectories({searchUrl}, false);
    auto tabWidget = m_mainWindow->findChild<DolphinTabWidget *>("tabWidget");
    QVERIFY(tabWidget);
    auto *container = tabWidget->currentTabPage()->activeViewContainer();
    QVERIFY(container);

    QCOMPARE(container->view()->viewPropertiesContext(), QStringLiteral("search"));
}

void DolphinMainWindowTest::testActiveViewAfterClosingSplitView_data()
{
    QTest::addColumn<bool>("closeLeftView");

    QTest::newRow("close left view") << true;
    QTest::newRow("close right view") << false;
}

void DolphinMainWindowTest::testActiveViewAfterClosingSplitView()
{
    m_mainWindow->openDirectories({QUrl::fromLocalFile(QDir::homePath())}, false);
    m_mainWindow->show();
#ifdef Q_OS_WIN
    if (!QTest::qWaitForWindowExposed(m_mainWindow.data())) {
        QSKIP("Window not exposed on Windows, probably running in a headless CI environment.");
    }
#else
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
#endif
    QVERIFY(m_mainWindow->isVisible());

    auto tabWidget = m_mainWindow->findChild<DolphinTabWidget *>("tabWidget");
    QVERIFY(tabWidget);
    QVERIFY(tabWidget->currentTabPage()->primaryViewContainer());
    QVERIFY(!tabWidget->currentTabPage()->secondaryViewContainer());

    // Open split view.
    m_mainWindow->actionCollection()->action(QStringLiteral("split_view"))->trigger();
    QVERIFY(tabWidget->currentTabPage()->splitViewEnabled());
    QVERIFY(tabWidget->currentTabPage()->secondaryViewContainer());

    // Make sure the right view is the active one.
    auto leftViewContainer = tabWidget->currentTabPage()->primaryViewContainer();
    auto rightViewContainer = tabWidget->currentTabPage()->secondaryViewContainer();
    QVERIFY(!leftViewContainer->isActive());
    QVERIFY(rightViewContainer->isActive());

    QFETCH(bool, closeLeftView);
    if (closeLeftView) {
        // Activate left view.
        leftViewContainer->setActive(true);
        QVERIFY(leftViewContainer->isActive());
        QVERIFY(!rightViewContainer->isActive());

        // Close left view. The secondary view (which was on the right) will become the primary one and must be active.
        m_mainWindow->actionCollection()->action(QStringLiteral("split_view"))->trigger();
        QVERIFY(!leftViewContainer->isActive());
        QVERIFY(rightViewContainer->isActive());
        QCOMPARE(rightViewContainer, tabWidget->currentTabPage()->activeViewContainer());
    } else {
        // Close right view. The left view will become active.
        m_mainWindow->actionCollection()->action(QStringLiteral("split_view"))->trigger();
        QVERIFY(leftViewContainer->isActive());
        QVERIFY(!rightViewContainer->isActive());
        QCOMPARE(leftViewContainer, tabWidget->currentTabPage()->activeViewContainer());
    }
}

void DolphinMainWindowTest::testMoveSplitViewToTabsKeepsBothFolders_data()
{
    QTest::addColumn<int>("closeSplitViewChoice");
    QTest::addColumn<bool>("leftViewActive");

    using Choice = GeneralSettings::EnumCloseSplitViewChoice;
    for (const int choice : {Choice::ActiveView, Choice::InactiveView, Choice::RightView}) {
        for (const bool leftViewActive : {true, false}) {
            QTest::addRow("choice %d, %s view active", choice, leftViewActive ? "left" : "right") << choice << leftViewActive;
        }
    }
}

// Whale: "Split View To Tabs" moves the active view to a new tab and keeps the other one, whichever
// view the settings close otherwise.
void DolphinMainWindowTest::testMoveSplitViewToTabsKeepsBothFolders()
{
    QFETCH(int, closeSplitViewChoice);
    QFETCH(bool, leftViewActive);

    const int savedChoice = GeneralSettings::closeSplitViewChoice();
    GeneralSettings::self()->setCloseSplitViewChoice(closeSplitViewChoice);
    auto restoreChoice = qScopeGuard([savedChoice] {
        GeneralSettings::self()->setCloseSplitViewChoice(savedChoice);
    });

    const QUrl leftUrl = QUrl::fromLocalFile(QDir::homePath());
    QVERIFY(QDir(QDir::homePath()).mkpath(QStringLiteral("moveSplitRight")));
    const QUrl rightUrl = QUrl::fromLocalFile(QDir::homePath() + QStringLiteral("/moveSplitRight"));

    m_mainWindow->openDirectories({leftUrl, rightUrl}, true);
    m_mainWindow->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));

    auto tabWidget = m_mainWindow->findChild<DolphinTabWidget *>("tabWidget");
    QVERIFY(tabWidget);
    QCOMPARE(tabWidget->count(), 1);
    DolphinTabPage *tabPage = tabWidget->currentTabPage();
    QVERIFY(tabPage->splitViewEnabled());
    auto leftViewContainer = tabPage->primaryViewContainer();
    auto rightViewContainer = tabPage->secondaryViewContainer();
    QCOMPARE(leftViewContainer->url(), leftUrl);
    QCOMPARE(rightViewContainer->url(), rightUrl);

    (leftViewActive ? leftViewContainer : rightViewContainer)->setActive(true);
    // The new tab has a single view, also where new tabs open with a split view.
    GeneralSettings::setSplitViewAtStartup(GeneralSettings::EnumSplitViewAtStartup::AlwaysSplit);
    auto singleView = qScopeGuard([] {
        TestHelpers::openNewWindowsInSingleView();
    });
    const QUrl movedUrl = leftViewActive ? leftUrl : rightUrl;
    const QUrl keptUrl = leftViewActive ? rightUrl : leftUrl;

    m_mainWindow->actionCollection()->action(QStringLiteral("move_to_tabs_split_view"))->trigger();

    QCOMPARE(tabWidget->count(), 2);
    QVERIFY(!tabPage->splitViewEnabled());
    QCOMPARE(tabPage->primaryViewContainer(), leftViewActive ? rightViewContainer : leftViewContainer);
    QCOMPARE(tabPage->primaryViewContainer()->url(), keptUrl);
    QVERIFY(!tabWidget->tabPageAt(1)->splitViewEnabled());
    QCOMPARE(tabWidget->tabPageAt(1)->primaryViewContainer()->url(), movedUrl);
}

void DolphinMainWindowTest::testEachViewOfASplitViewKeepsItsGlobalStyle_data()
{
    QTest::addColumn<bool>("closeLeftView");

    QTest::newRow("close right view") << false;
    QTest::newRow("close left view") << true;
}

// Whale (PI): with one style for all folders, the left and the right view each keep their own
// style. The view that is left when the split view closes is the left one and keeps its style, so
// a new window starts with it.
void DolphinMainWindowTest::testEachViewOfASplitViewKeepsItsGlobalStyle()
{
    QFETCH(bool, closeLeftView);

    const bool globalViewProps = GeneralSettings::globalViewProps();
    GeneralSettings::self()->setGlobalViewProps(true);
    DolphinView::Mode previousMode;
    {
        const ViewProperties left{QUrl()};
        previousMode = left.viewMode();
    }
    // The other tests start from the style they found, in both views.
    auto restore = qScopeGuard([globalViewProps, previousMode] {
        for (const auto role : {DolphinView::PanelRole::Left, DolphinView::PanelRole::Right}) {
            ViewProperties props{QUrl(), role};
            props.setViewMode(previousMode);
        }
        GeneralSettings::self()->setGlobalViewProps(globalViewProps);
    });

    m_mainWindow->openDirectories({QUrl::fromLocalFile(QDir::homePath())}, false);
    m_mainWindow->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));

    auto tabWidget = m_mainWindow->findChild<DolphinTabWidget *>("tabWidget");
    QVERIFY(tabWidget);
    DolphinTabPage *tabPage = tabWidget->currentTabPage();
    m_mainWindow->actionCollection()->action(QStringLiteral("split_view"))->trigger();
    QVERIFY(tabPage->splitViewEnabled());
    DolphinView *leftView = tabPage->primaryViewContainer()->view();
    DolphinView *rightView = tabPage->secondaryViewContainer()->view();
    QCOMPARE(leftView->panelRole(), DolphinView::PanelRole::Left);
    QCOMPARE(rightView->panelRole(), DolphinView::PanelRole::Right);

    leftView->setViewMode(DolphinView::CompactView);
    rightView->setViewMode(DolphinView::IconsView);
    QCOMPARE(ViewProperties(QUrl(), DolphinView::PanelRole::Left).viewMode(), DolphinView::CompactView);
    QCOMPARE(ViewProperties(QUrl(), DolphinView::PanelRole::Right).viewMode(), DolphinView::IconsView);

    if (closeLeftView) {
        tabPage->primaryViewContainer()->setActive(true);
        using Choice = GeneralSettings::EnumCloseSplitViewChoice;
        const int choice = GeneralSettings::closeSplitViewChoice();
        GeneralSettings::self()->setCloseSplitViewChoice(Choice::ActiveView);
        m_mainWindow->actionCollection()->action(QStringLiteral("split_view"))->trigger();
        GeneralSettings::self()->setCloseSplitViewChoice(choice);
    } else {
        m_mainWindow->closeRightSplitView();
    }
    QVERIFY(!tabPage->splitViewEnabled());
    DolphinView *remainingView = tabPage->primaryViewContainer()->view();
    QCOMPARE(remainingView, closeLeftView ? rightView : leftView);
    QCOMPARE(remainingView->panelRole(), DolphinView::PanelRole::Left);
    const DolphinView::Mode remainingMode = closeLeftView ? DolphinView::IconsView : DolphinView::CompactView;
    QCOMPARE(remainingView->viewMode(), remainingMode);

    // What a new window shows: the left view with the style of the remaining one, and a right
    // view with its own style.
    QCOMPARE(ViewProperties(QUrl(), DolphinView::PanelRole::Left).viewMode(), remainingMode);
    QCOMPARE(ViewProperties(QUrl(), DolphinView::PanelRole::Right).viewMode(), DolphinView::IconsView);

    // Going to another folder keeps the style of the view (VS), not the one of the other view.
    QVERIFY(QDir(QDir::homePath()).mkpath(QStringLiteral("eachViewStyle")));
    remainingView->setUrl(QUrl::fromLocalFile(QDir::homePath() + QStringLiteral("/eachViewStyle")));
    QCOMPARE(remainingView->viewMode(), remainingMode);

    // Opening the split view again gives the right view its own style.
    m_mainWindow->actionCollection()->action(QStringLiteral("split_view"))->trigger();
    QVERIFY(tabPage->splitViewEnabled());
    QCOMPARE(tabPage->secondaryViewContainer()->view()->viewMode(), DolphinView::IconsView);
    QCOMPARE(tabPage->primaryViewContainer()->view()->viewMode(), remainingMode);
}

namespace
{
/** Turns on one style for all folders for a test and puts back what it found, in both roles. */
auto useGlobalViewProps()
{
    // Saved, since DolphinView::readSettings() loads the settings again. Saving would also tell
    // the windows about the other settings the tests changed, so it is done with signals blocked.
    const bool globalViewProps = GeneralSettings::globalViewProps();
    GeneralSettings::self()->setGlobalViewProps(true);
    {
        const QSignalBlocker blocker(GeneralSettings::self());
        GeneralSettings::self()->save();
    }
    DolphinView::Mode previousMode;
    {
        const ViewProperties left{QUrl()};
        previousMode = left.viewMode();
    }
    return qScopeGuard([globalViewProps, previousMode] {
        for (const auto role : {DolphinView::PanelRole::Left, DolphinView::PanelRole::Right}) {
            ViewProperties props{QUrl(), role};
            props.setViewMode(previousMode);
        }
        GeneralSettings::self()->setGlobalViewProps(globalViewProps);
        const QSignalBlocker blocker(GeneralSettings::self());
        GeneralSettings::self()->save();
    });
}
}

void DolphinMainWindowTest::testMovedViewKeepsItsStyle_data()
{
    QTest::addColumn<bool>("fromSplitButton");

    QTest::newRow("split button menu") << true;
    QTest::newRow("window action, right view active") << false;
}

// Whale (VS): a view moved to a tab of its own takes its style along, and the view that stays
// keeps its own.
void DolphinMainWindowTest::testMovedViewKeepsItsStyle()
{
    QFETCH(bool, fromSplitButton);
    auto restore = useGlobalViewProps();

    m_mainWindow->openDirectories({QUrl::fromLocalFile(QDir::homePath())}, false);
    m_mainWindow->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
    auto tabWidget = m_mainWindow->findChild<DolphinTabWidget *>("tabWidget");
    DolphinTabPage *tabPage = tabWidget->currentTabPage();
    m_mainWindow->actionCollection()->action(QStringLiteral("split_view"))->trigger();
    QVERIFY(tabPage->splitViewEnabled());
    DolphinView *leftView = tabPage->primaryViewContainer()->view();
    leftView->setViewMode(DolphinView::CompactView);
    tabPage->secondaryViewContainer()->view()->setViewMode(DolphinView::IconsView);

    if (fromSplitButton) {
        m_mainWindow->moveRightSplitViewToTab();
    } else {
        tabPage->secondaryViewContainer()->setActive(true);
        m_mainWindow->actionCollection()->action(QStringLiteral("move_to_tabs_split_view"))->trigger();
    }
    QCOMPARE(tabWidget->count(), 2);
    QVERIFY(!tabPage->splitViewEnabled());
    QCOMPARE(tabPage->primaryViewContainer()->view(), leftView);
    QCOMPARE(leftView->viewMode(), DolphinView::CompactView);
    DolphinView *movedView = tabWidget->tabPageAt(1)->primaryViewContainer()->view();
    QCOMPARE(movedView->viewMode(), DolphinView::IconsView);
    // Moving writes nothing down: the style new left views start with stays the one chosen there.
    QCOMPARE(ViewProperties(QUrl(), DolphinView::PanelRole::Left).viewMode(), DolphinView::CompactView);
    QCOMPARE(ViewProperties(QUrl(), DolphinView::PanelRole::Right).viewMode(), DolphinView::IconsView);

    // It keeps that style in other folders, and a change there is written down for its position.
    QVERIFY(QDir(QDir::homePath()).mkpath(QStringLiteral("moved")));
    movedView->setUrl(QUrl::fromLocalFile(QDir::homePath() + QStringLiteral("/moved")));
    QCOMPARE(movedView->viewMode(), DolphinView::IconsView);
    movedView->setViewMode(DolphinView::DetailsView);
    QCOMPARE(ViewProperties(QUrl(), DolphinView::PanelRole::Left).viewMode(), DolphinView::DetailsView);
    QCOMPARE(leftView->viewMode(), DolphinView::CompactView);
}

// Whale (VS): with one style for all folders, two views at the same position (here the views
// of two tabs) keep their own style: going to another folder does not take the style the other
// one wrote last.
void DolphinMainWindowTest::testViewsOfOneRoleKeepTheirOwnStyle()
{
    auto restore = useGlobalViewProps();
    QVERIFY(QDir(QDir::homePath()).mkpath(QStringLiteral("ownStyle")));
    const QUrl home = QUrl::fromLocalFile(QDir::homePath());
    const QUrl subFolder = QUrl::fromLocalFile(QDir::homePath() + QStringLiteral("/ownStyle"));

    m_mainWindow->openDirectories({home}, false);
    m_mainWindow->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
    auto tabWidget = m_mainWindow->findChild<DolphinTabWidget *>("tabWidget");
    DolphinView *first = tabWidget->currentTabPage()->primaryViewContainer()->view();
    first->setViewMode(DolphinView::CompactView);
    DolphinView *second = m_mainWindow->openNewTab(home)->primaryViewContainer()->view();
    QCOMPARE(second->panelRole(), DolphinView::PanelRole::Left);
    second->setViewMode(DolphinView::IconsView);
    QCOMPARE(first->viewMode(), DolphinView::CompactView);

    first->setUrl(subFolder);
    QCOMPARE(first->viewMode(), DolphinView::CompactView);
    first->setUrl(home);
    QCOMPARE(second->viewMode(), DolphinView::IconsView);
}

// Whale (VS): with one style for all folders, the trash still shows its own style, and leaving
// it gives the view back the style it had.
void DolphinMainWindowTest::testAPlaceWithItsOwnStyleIsLeftForTheOwnStyle()
{
    const QUrl trashUrl(QStringLiteral("trash:/"));
    if (!KProtocolManager::supportsListing(trashUrl)) {
        QSKIP("The trash worker is not installed.");
    }
    auto restore = useGlobalViewProps();
    const QUrl home = QUrl::fromLocalFile(QDir::homePath());

    m_mainWindow->openDirectories({home}, false);
    m_mainWindow->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
    DolphinView *view = m_mainWindow->activeViewContainer()->view();
    view->setViewMode(DolphinView::CompactView);

    view->setUrl(trashUrl);
    QCOMPARE(view->viewMode(), DolphinView::DetailsView);
    view->setUrl(home);
    QCOMPARE(view->viewMode(), DolphinView::CompactView);
}

// Whale (VS): applying the settings (any page of the settings dialog) does not read the style of
// the view again, which another view at the same position may have written last.
void DolphinMainWindowTest::testApplyingSettingsKeepsTheOwnStyle()
{
    auto restore = useGlobalViewProps();
    const QUrl home = QUrl::fromLocalFile(QDir::homePath());

    m_mainWindow->openDirectories({home}, false);
    m_mainWindow->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
    auto tabWidget = m_mainWindow->findChild<DolphinTabWidget *>("tabWidget");
    DolphinView *first = tabWidget->currentTabPage()->primaryViewContainer()->view();
    first->setViewMode(DolphinView::CompactView);
    DolphinView *second = m_mainWindow->openNewTab(home)->primaryViewContainer()->view();
    second->setViewMode(DolphinView::IconsView);

    m_mainWindow->refreshViews();
    QCOMPARE(first->viewMode(), DolphinView::CompactView);
    QCOMPARE(second->viewMode(), DolphinView::IconsView);
}

// Whale (VS): the dialog of the view properties shows the style of the view, also where another
// view at its position wrote its style last.
void DolphinMainWindowTest::testThePropertiesDialogShowsTheOwnStyle()
{
    auto restore = useGlobalViewProps();
    const QUrl home = QUrl::fromLocalFile(QDir::homePath());

    m_mainWindow->openDirectories({home}, false);
    m_mainWindow->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
    auto tabWidget = m_mainWindow->findChild<DolphinTabWidget *>("tabWidget");
    DolphinView *first = tabWidget->currentTabPage()->primaryViewContainer()->view();
    first->setViewMode(DolphinView::CompactView);
    m_mainWindow->openNewTab(home)->primaryViewContainer()->view()->setViewMode(DolphinView::IconsView);

    ViewPropertiesDialog dialog(first);
    const auto comboBoxes = dialog.findChildren<QComboBox *>();
    QVERIFY(!comboBoxes.isEmpty());
    QCOMPARE(comboBoxes.first()->currentIndex(), 1); // Icons, Compact, Details
}

// Whale (VS): turning one style for all folders on reads the style of the position again, which
// the settings page wrote from the current folder; the style the view had before is gone.
void DolphinMainWindowTest::testTurningOnOneStyleForAllFoldersReadsIt()
{
    auto restore = useGlobalViewProps();
    const QUrl home = QUrl::fromLocalFile(QDir::homePath());

    m_mainWindow->openDirectories({home}, false);
    m_mainWindow->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
    DolphinView *view = m_mainWindow->activeViewContainer()->view();
    view->setViewMode(DolphinView::CompactView);

    const QSignalBlocker blocker(GeneralSettings::self());
    GeneralSettings::self()->setGlobalViewProps(false);
    GeneralSettings::self()->save();
    view->readSettings();
    {
        ViewProperties left{QUrl()};
        left.setViewMode(DolphinView::DetailsView);
    }
    GeneralSettings::self()->setGlobalViewProps(true);
    GeneralSettings::self()->save();
    view->readSettings();
    QCOMPARE(view->viewMode(), DolphinView::DetailsView);
}

void DolphinMainWindowTest::testSplitViewAtStartup_data()
{
    QTest::addColumn<int>("splitViewAtStartup");
    QTest::addColumn<bool>("splitWhenClosed");
    QTest::addColumn<bool>("expectedSplit");

    using Choice = GeneralSettings::EnumSplitViewAtStartup;
    QTest::newRow("last state, split") << int(Choice::LastState) << true << true;
    QTest::newRow("last state, single") << int(Choice::LastState) << false << false;
    QTest::newRow("always split") << int(Choice::AlwaysSplit) << false << true;
    QTest::newRow("always single") << int(Choice::AlwaysSingle) << true << false;
}

// Whale (PI3): new windows and tabs open with a split view always, never, or as the last window
// showed it when it closed.
void DolphinMainWindowTest::testSplitViewAtStartup()
{
    QFETCH(int, splitViewAtStartup);
    QFETCH(bool, splitWhenClosed);
    QFETCH(bool, expectedSplit);

    // The other tests start with a single view. Saving would split the views of open windows.
    // Closing a window also saves the settings version, after which new windows no longer hide
    // the panels of a first start: they would open in every later test.
    const int version = GeneralSettings::version();
    auto restore = qScopeGuard([version] {
        TestHelpers::openNewWindowsInSingleView();
        GeneralSettings::setVersion(version);
        GeneralSettings::self()->save();
    });
    GeneralSettings::setSplitViewAtStartup(GeneralSettings::EnumSplitViewAtStartup::LastState);

    const QUrl home = QUrl::fromLocalFile(QDir::homePath());
    m_mainWindow->openDirectories({home}, false);
    m_mainWindow->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
    auto tabWidget = m_mainWindow->findChild<DolphinTabWidget *>("tabWidget");
    QVERIFY(tabWidget);
    // Toggling remembers the state, closing the window as well: open and close it once, so that
    // the state the window closes with is the one that counts.
    tabWidget->currentTabPage()->setSplitViewEnabled(!splitWhenClosed, WithoutAnimation);
    tabWidget->currentTabPage()->setSplitViewEnabled(splitWhenClosed, WithoutAnimation);
    QCOMPARE(WhaleSplitViewStartup::openInSplitView(), splitWhenClosed);
    // The window closes on the first tab, after the other one was toggled last.
    m_mainWindow->openNewTab(home);
    QCOMPARE(tabWidget->count(), 2);
    tabWidget->setCurrentIndex(0);
    tabWidget->tabPageAt(1)->setSplitViewEnabled(!tabWidget->tabPageAt(1)->splitViewEnabled(), WithoutAnimation);
    tabWidget->tabPageAt(1)->setSplitViewEnabled(!splitWhenClosed, WithoutAnimation);
    QVERIFY(m_mainWindow->close());

    GeneralSettings::setSplitViewAtStartup(splitViewAtStartup);
    QCOMPARE(WhaleSplitViewStartup::openInSplitView(), expectedSplit);

    m_mainWindow.reset(new DolphinMainWindow());
    m_mainWindow->openDirectories({home}, false);
    tabWidget = m_mainWindow->findChild<DolphinTabWidget *>("tabWidget");
    QCOMPARE(tabWidget->currentTabPage()->splitViewEnabled(), expectedSplit);
    // New tabs open the same way.
    m_mainWindow->openNewTab(home);
    QCOMPARE(tabWidget->tabPageAt(1)->splitViewEnabled(), expectedSplit);
}

void DolphinMainWindowTest::testSplitViewAtStartupMigration_data()
{
    QTest::addColumn<bool>("formerSplitView");
    QTest::addColumn<int>("expected");

    using Choice = GeneralSettings::EnumSplitViewAtStartup;
    QTest::newRow("split") << true << int(Choice::AlwaysSplit);
    QTest::newRow("single") << false << int(Choice::LastState);
}

// Whale (PI3): the former option "Open new windows in split view mode" becomes "always" where it
// was on. Off was the default rather than a choice, so it becomes the last state.
void DolphinMainWindowTest::testSplitViewAtStartupMigration()
{
    QFETCH(bool, formerSplitView);
    QFETCH(int, expected);

    auto restore = qScopeGuard([] {
        TestHelpers::openNewWindowsInSingleView();
        const QSignalBlocker blocker(GeneralSettings::self());
        GeneralSettings::self()->save();
    });
    // Starts from the default choice. Only this setting is reset: the other tests rely on the
    // settings of initTestCase(), e.g. the zoom slider that testAccessibilityTree() reaches.
    GeneralSettings::setSplitViewAtStartup(GeneralSettings::EnumSplitViewAtStartup::LastState);
    KConfigGroup general(GeneralSettings::self()->config(), QStringLiteral("General"));
    general.writeEntry("SplitView", formerSplitView);

    {
        const QSignalBlocker blocker(GeneralSettings::self());
        WhaleSplitViewStartup::migrate();
    }
    QCOMPARE(int(GeneralSettings::splitViewAtStartup()), expected);
    QVERIFY(!general.hasKey(QStringLiteral("SplitView")));

    // Once is enough: a later choice stays.
    GeneralSettings::setSplitViewAtStartup(GeneralSettings::EnumSplitViewAtStartup::AlwaysSingle);
    WhaleSplitViewStartup::migrate();
    QCOMPARE(int(GeneralSettings::splitViewAtStartup()), int(GeneralSettings::EnumSplitViewAtStartup::AlwaysSingle));
}

// Test case for bug #385111
void DolphinMainWindowTest::testUpdateWindowTitleAfterClosingSplitView()
{
    m_mainWindow->openDirectories({QUrl::fromLocalFile(QDir::homePath())}, false);
    m_mainWindow->show();
#ifdef Q_OS_WIN
    if (!QTest::qWaitForWindowExposed(m_mainWindow.data())) {
        QSKIP("Window not exposed on Windows, probably running in a headless CI environment.");
    }
#else
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
#endif
    QVERIFY(m_mainWindow->isVisible());

    auto tabWidget = m_mainWindow->findChild<DolphinTabWidget *>("tabWidget");
    QVERIFY(tabWidget);
    QVERIFY(tabWidget->currentTabPage()->primaryViewContainer());
    QVERIFY(!tabWidget->currentTabPage()->secondaryViewContainer());

    // Open split view.
    m_mainWindow->actionCollection()->action(QStringLiteral("split_view"))->trigger();
    QVERIFY(tabWidget->currentTabPage()->splitViewEnabled());
    QVERIFY(tabWidget->currentTabPage()->secondaryViewContainer());

    // Make sure the right view is the active one.
    auto leftViewContainer = tabWidget->currentTabPage()->primaryViewContainer();
    auto rightViewContainer = tabWidget->currentTabPage()->secondaryViewContainer();
    QVERIFY(!leftViewContainer->isActive());
    QVERIFY(rightViewContainer->isActive());

    // Activate left view.
    leftViewContainer->setActive(true);
    QVERIFY(leftViewContainer->isActive());
    QVERIFY(!rightViewContainer->isActive());

    // Close split view. The secondary view (which was on the right) will become the primary one and must be active.
    m_mainWindow->actionCollection()->action(QStringLiteral("split_view"))->trigger();
    QVERIFY(!leftViewContainer->isActive());
    QVERIFY(rightViewContainer->isActive());
    QCOMPARE(rightViewContainer, tabWidget->currentTabPage()->activeViewContainer());

    // Change URL and make sure we emit the currentUrlChanged signal (which triggers the window title update).
    QSignalSpy currentUrlChangedSpy(tabWidget, &DolphinTabWidget::currentUrlChanged);
    tabWidget->currentTabPage()->activeViewContainer()->setUrl(QUrl::fromLocalFile(QDir::rootPath()));
    QCOMPARE(currentUrlChangedSpy.count(), 1);
}

// Test case for bug #402641
void DolphinMainWindowTest::testUpdateWindowTitleAfterChangingSplitView()
{
    m_mainWindow->openDirectories({QUrl::fromLocalFile(QDir::homePath())}, false);
    m_mainWindow->show();
#ifdef Q_OS_WIN
    if (!QTest::qWaitForWindowExposed(m_mainWindow.data())) {
        QSKIP("Window not exposed on Windows, probably running in a headless CI environment.");
    }
#else
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
#endif
    QVERIFY(m_mainWindow->isVisible());

    auto tabWidget = m_mainWindow->findChild<DolphinTabWidget *>("tabWidget");
    QVERIFY(tabWidget);

    // Open split view.
    m_mainWindow->actionCollection()->action(QStringLiteral("split_view"))->trigger();
    QVERIFY(tabWidget->currentTabPage()->splitViewEnabled());

    auto leftViewContainer = tabWidget->currentTabPage()->primaryViewContainer();
    auto rightViewContainer = tabWidget->currentTabPage()->secondaryViewContainer();

    // Store old window title.
    const auto oldTitle = m_mainWindow->windowTitle();

    // Change URL in the right view and make sure the title gets updated.
    rightViewContainer->setUrl(QUrl::fromLocalFile(QDir::rootPath()));
    QVERIFY(m_mainWindow->windowTitle() != oldTitle);

    // Activate back the left view and check whether the old title gets restored.
    leftViewContainer->setActive(true);
    QCOMPARE(m_mainWindow->windowTitle(), oldTitle);
}

// Test case for bug #397910
void DolphinMainWindowTest::testOpenInNewTabTitle()
{
    const QUrl homePathUrl{QUrl::fromLocalFile(QDir::homePath())};
    m_mainWindow->openDirectories({homePathUrl}, false);
    m_mainWindow->show();
#ifdef Q_OS_WIN
    if (!QTest::qWaitForWindowExposed(m_mainWindow.data())) {
        QSKIP("Window not exposed on Windows, probably running in a headless CI environment.");
    }
#else
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
#endif
    QVERIFY(m_mainWindow->isVisible());

    auto tabWidget = m_mainWindow->findChild<DolphinTabWidget *>("tabWidget");
    QVERIFY(tabWidget);

    const QUrl tempPathUrl{QUrl::fromLocalFile(QDir::tempPath())};
    tabWidget->openNewTab(tempPathUrl);
    QCOMPARE(tabWidget->count(), 2);
    QVERIFY(tabWidget->tabText(0) != tabWidget->tabText(1));

    QVERIFY2(!tabWidget->tabIcon(0).isNull() && !tabWidget->tabIcon(1).isNull(), "Tabs are supposed to have icons.");
    QCOMPARE(KIO::iconNameForUrl(homePathUrl), tabWidget->tabIcon(0).name());
    QCOMPARE(KIO::iconNameForUrl(tempPathUrl), tabWidget->tabIcon(1).name());
}

// A URL handed to handleUrl, which is what a link in a tooltip or in the information panel does, ends up in
// the view when it is a folder. The type is settled by a job, so the view changes after the call rather than
// during it.
void DolphinMainWindowTest::testHandleUrlOpensAFolderInTheView()
{
    TestDir dir;
    dir.createDir("folder");
    const QUrl folderUrl = QUrl::fromLocalFile(dir.path() + QLatin1String("/folder"));

    m_mainWindow->openDirectories({dir.url()}, false);
    m_mainWindow->show();
#ifdef Q_OS_WIN
    if (!QTest::qWaitForWindowExposed(m_mainWindow.data())) {
        QSKIP("Window not exposed on Windows, probably running in a headless CI environment.");
    }
#else
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
#endif
    QCOMPARE(m_mainWindow->activeViewContainer()->url(), dir.url());

    m_mainWindow->handleUrl(folderUrl);

    // The type is settled by a job, so nothing has moved by the time the call returns.
    QCOMPARE(m_mainWindow->activeViewContainer()->url(), dir.url());
    QTRY_COMPARE(m_mainWindow->activeViewContainer()->url(), folderUrl);
}

void DolphinMainWindowTest::testNewFileMenuEnabled_data()
{
    QTest::addColumn<QUrl>("activeViewUrl");
    QTest::addColumn<bool>("expectedEnabled");

    QTest::newRow("home") << QUrl::fromLocalFile(QDir::homePath()) << true;
    QTest::newRow("root") << QUrl::fromLocalFile(QDir::rootPath()) << false;
    QTest::newRow("trash") << QUrl::fromUserInput(QStringLiteral("trash:/")) << false;
}

void DolphinMainWindowTest::testNewFileMenuEnabled()
{
    QFETCH(QUrl, activeViewUrl);
    m_mainWindow->openDirectories({activeViewUrl}, false);
    m_mainWindow->show();
#ifdef Q_OS_WIN
    if (!QTest::qWaitForWindowExposed(m_mainWindow.data())) {
        QSKIP("Window not exposed on Windows, probably running in a headless CI environment.");
    }
#else
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
#endif
    QVERIFY(m_mainWindow->isVisible());

    auto newFileMenu = m_mainWindow->findChild<DolphinNewFileMenu *>("new_menu");
    QVERIFY(newFileMenu);

    QFETCH(bool, expectedEnabled);
    QTRY_COMPARE(newFileMenu->isEnabled(), expectedEnabled);
}

bool DolphinMainWindowTest::createDirectory(QAction *action, const QString &name)
{
    if (!QTest::qWaitFor([this, action] {
            return action->isEnabled() && !m_mainWindow->m_newFileMenu->isCreateDirectoryRunning();
        })) {
        return false;
    }
    action->trigger();
    if (!QTest::qWaitFor([] {
            return QApplication::activeModalWidget() != nullptr;
        })) {
        return false;
    }
    QWidget *dialog = QApplication::activeModalWidget()->focusWidget();
    if (!dialog) {
        return false;
    }
    QTest::keyClicks(dialog, name);
    QTest::keyClick(dialog, Qt::Key_Enter);
    return QTest::qWaitFor([] {
        return QApplication::activeModalWidget() == nullptr;
    });
}

void DolphinMainWindowTest::testCreateDirectoryFocus_data()
{
    QTest::addColumn<DolphinView::Mode>("viewMode");

    QTest::newRow("icons") << DolphinView::IconsView;
    QTest::newRow("expandable details") << DolphinView::DetailsView;
}

/**
 * A new directory gets selected and focused in every view mode, even if something else was selected before.
 */
void DolphinMainWindowTest::testCreateDirectoryFocus()
{
    QFETCH(DolphinView::Mode, viewMode);

    QScopedPointer<TestDir> testDir{new TestDir()};
    testDir->createFile("selected-file");
    const QUrl selectedFileUrl = QUrl::fromLocalFile(testDir->url().toLocalFile() + "/selected-file");
    // sorts before "selected-file", so inserting it shifts the index of the pre-selected item
    const QUrl newDirectoryUrl = QUrl::fromLocalFile(testDir->url().toLocalFile() + "/new-directory");

    // this setting is global and persisted, so restore it even when the test aborts early
    const bool expandableFoldersBefore = DetailsModeSettings::expandableFolders();
    auto restoreExpandableFolders = qScopeGuard([expandableFoldersBefore] {
        DetailsModeSettings::setExpandableFolders(expandableFoldersBefore);
        DetailsModeSettings::self()->save();
    });
    DetailsModeSettings::setExpandableFolders(true);
    DetailsModeSettings::self()->save();

    m_mainWindow->openDirectories({QDir::cleanPath(testDir->url().toString())}, false);
    m_mainWindow->show();
#ifdef Q_OS_WIN
    if (!QTest::qWaitForWindowExposed(m_mainWindow.data())) {
        QSKIP("Window not exposed on Windows, probably running in a headless CI environment.");
    }
#else
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
#endif
    QVERIFY(m_mainWindow->isVisible());

    DolphinView *view = m_mainWindow->m_activeViewContainer->view();
    view->setViewMode(viewMode);
    QCOMPARE(view->m_view->supportsItemExpanding(), viewMode == DolphinView::DetailsView);

    QTRY_COMPARE(view->items().count(), 1);

    KItemListSelectionManager *selectionManager = view->m_container->controller()->selectionManager();
    const auto currentItemUrl = [view, selectionManager]() {
        return view->m_model->fileItem(selectionManager->currentItem()).url();
    };

    // a pre-existing selection used to prevent the new directory from being selected
    view->forceUrlsSelection(selectedFileUrl, {selectedFileUrl});
    view->updateViewState();
    QCOMPARE(view->selectedItems().urlList(), QList<QUrl>{selectedFileUrl});
    QCOMPARE(currentItemUrl(), selectedFileUrl);

    QAction *createDirectoryAction = m_mainWindow->actionCollection()->action(QStringLiteral("create_dir"));
    QVERIFY(createDirectoryAction);
    QVERIFY(createDirectory(createDirectoryAction, QStringLiteral("new-directory")));

    QTRY_COMPARE(view->items().count(), 2);

    QTRY_COMPARE(view->selectedItems().urlList(), QList<QUrl>{newDirectoryUrl});
    QTRY_COMPARE(currentItemUrl(), newDirectoryUrl);
}

void DolphinMainWindowTest::testCreateSubdirectory()
{
    QScopedPointer<TestDir> testDir{new TestDir()};
    testDir->createDir("parent");
    testDir->createFile("a-file");
    const QUrl parentUrl = QUrl::fromLocalFile(testDir->url().toLocalFile() + "/parent");
    const QUrl fileUrl = QUrl::fromLocalFile(testDir->url().toLocalFile() + "/a-file");

    m_mainWindow->openDirectories({QDir::cleanPath(testDir->url().toString())}, false);
    m_mainWindow->show();
#ifdef Q_OS_WIN
    if (!QTest::qWaitForWindowExposed(m_mainWindow.data())) {
        QSKIP("Window not exposed on Windows, probably running in a headless CI environment.");
    }
#else
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
#endif

    DolphinView *view = m_mainWindow->m_activeViewContainer->view();
    QTRY_COMPARE(view->items().count(), 2);

    QAction *createSubdir = m_mainWindow->actionCollection()->action(QStringLiteral("create_subdir"));
    QVERIFY(createSubdir);
    QAction *createInView = m_mainWindow->actionCollection()->action(QStringLiteral("create_dir"));
    QVERIFY(createInView);

    QVERIFY(createSubdir->shortcut().isEmpty());

    // With nothing selected there is no subfolder to create in, so this acts like create_dir.
    QTRY_VERIFY(createSubdir->isEnabled());
    QVERIFY(createDirectory(createSubdir, QStringLiteral("no-selection")));
    QTRY_VERIFY(QFileInfo::exists(testDir->url().toLocalFile() + QStringLiteral("/no-selection")));

    view->forceUrlsSelection(fileUrl, {fileUrl});
    view->updateViewState();
    QTRY_COMPARE(view->selectedItems().urlList(), QList<QUrl>{fileUrl});
    QTRY_VERIFY(!createSubdir->isEnabled());

    view->forceUrlsSelection(parentUrl, {parentUrl});
    view->updateViewState();
    QTRY_COMPARE(view->selectedItems().urlList(), QList<QUrl>{parentUrl});
    QTRY_VERIFY(createSubdir->isEnabled());

    QVERIFY(createDirectory(createSubdir, QStringLiteral("child")));
    QTRY_VERIFY(QFileInfo::exists(parentUrl.toLocalFile() + QStringLiteral("/child")));

    QTRY_VERIFY(!view->selectedItems().isEmpty());

    QVERIFY(createDirectory(createInView, QStringLiteral("sibling")));
    QTRY_VERIFY(QFileInfo::exists(testDir->url().toLocalFile() + QStringLiteral("/sibling")));
    QVERIFY(!QFileInfo::exists(parentUrl.toLocalFile() + QStringLiteral("/sibling")));
    QVERIFY(!QFileInfo::exists(parentUrl.toLocalFile() + QStringLiteral("/child/sibling")));
}

void DolphinMainWindowTest::testCreateFileAction()
{
    QScopedPointer<TestDir> testDir{new TestDir()};
    QString testDirUrl(QDir::cleanPath(testDir->url().toString()));
    m_mainWindow->openDirectories({testDirUrl}, false);
    m_mainWindow->show();
#ifdef Q_OS_WIN
    if (!QTest::qWaitForWindowExposed(m_mainWindow.data())) {
        QSKIP("Window not exposed on Windows, probably running in a headless CI environment.");
    }
#else
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
#endif
    QVERIFY(m_mainWindow->isVisible());

    QTRY_VERIFY_WITH_TIMEOUT(QApplication::activeWindow() != nullptr, 100);

    QCOMPARE(m_mainWindow->m_activeViewContainer->view()->items().count(), 0);

    auto createFileAction = m_mainWindow->actionCollection()->action(QStringLiteral("create_file"));
    QTRY_COMPARE(createFileAction->isEnabled(), true);

    createFileAction->setShortcut(QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_N));

    QSignalSpy createFileActionSpy(createFileAction, &QAction::triggered);

    QTest::keyClick(QApplication::activeWindow(), Qt::Key_N, Qt::ControlModifier | Qt::AltModifier);

    QTRY_COMPARE(createFileActionSpy.count(), 1);

    QTRY_VERIFY(QApplication::activeModalWidget() != nullptr);

    auto newFileDialog = QApplication::activeModalWidget()->focusWidget();
    QTest::keyClick(newFileDialog, Qt::Key_X);
    QTest::keyClick(newFileDialog, Qt::Key_Y);
    QTest::keyClick(newFileDialog, Qt::Key_Z);
    QTest::keyClick(newFileDialog, Qt::Key_Enter);

    QTRY_COMPARE(m_mainWindow->m_activeViewContainer->view()->items().count(), 1);

    QFile file(testDir->url().toLocalFile() + "/xyz.txt");
    QVERIFY(file.exists());
    QCOMPARE(file.size(), 0);
}

void DolphinMainWindowTest::testCreateFileActionRequiresWritePermission()
{
    QScopedPointer<TestDir> testDir{new TestDir()};
    QString testDirUrl(QDir::cleanPath(testDir->url().toString()));
    auto testDirAsFile = QFile(testDir->url().toLocalFile());

    // make test dir read only
    QVERIFY(testDirAsFile.setPermissions(QFileDevice::ReadOwner));

    m_mainWindow->openDirectories({testDirUrl}, false);
    m_mainWindow->show();
#ifdef Q_OS_WIN
    if (!QTest::qWaitForWindowExposed(m_mainWindow.data())) {
        QSKIP("Window not exposed on Windows, probably running in a headless CI environment.");
    }
#else
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
#endif
    QVERIFY(m_mainWindow->isVisible());

    QTRY_VERIFY_WITH_TIMEOUT(QApplication::activeWindow() != nullptr, 100);

    QCOMPARE(m_mainWindow->m_activeViewContainer->view()->items().count(), 0);

    auto createFileAction = m_mainWindow->actionCollection()->action(QStringLiteral("create_file"));
    QTRY_COMPARE(createFileAction->isEnabled(), false);

    createFileAction->setShortcut(QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_N));
    QTest::keyClick(QApplication::activeWindow(), Qt::Key_N, Qt::ControlModifier | Qt::AltModifier);

    QTRY_COMPARE(QApplication::activeModalWidget(), nullptr);

    QTRY_COMPARE(m_mainWindow->m_activeViewContainer->view()->items().count(), 0);

    QTRY_COMPARE(createFileAction->isEnabled(), false);

    QVERIFY(m_mainWindow->isVisible());
}

void DolphinMainWindowTest::testWindowTitle_data()
{
    QTest::addColumn<QUrl>("activeViewUrl");
    QTest::addColumn<QString>("expectedWindowTitle");

    // The English locale is forced in main(), so these titles are compared verbatim.
    QTest::newRow("home") << QUrl::fromLocalFile(QDir::homePath()) << QStringLiteral("Home");
    QTest::newRow("home with trailing slash") << QUrl::fromLocalFile(QStringLiteral("%1/").arg(QDir::homePath())) << QStringLiteral("Home");
    QTest::newRow("trash") << QUrl::fromUserInput(QStringLiteral("trash:/")) << QStringLiteral("Trash");
}

void DolphinMainWindowTest::testWindowTitle()
{
    QFETCH(QUrl, activeViewUrl);
    m_mainWindow->openDirectories({activeViewUrl}, false);
    m_mainWindow->show();
#ifdef Q_OS_WIN
    if (!QTest::qWaitForWindowExposed(m_mainWindow.data())) {
        QSKIP("Window not exposed on Windows, probably running in a headless CI environment.");
    }
#else
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
#endif
    QVERIFY(m_mainWindow->isVisible());

    QFETCH(QString, expectedWindowTitle);
    QCOMPARE(m_mainWindow->windowTitle(), expectedWindowTitle);
}

void DolphinMainWindowTest::testFocusLocationBar()
{
    const QUrl homePathUrl{QUrl::fromLocalFile(QDir::homePath())};
    m_mainWindow->openDirectories({homePathUrl}, false);
    m_mainWindow->show();
#ifdef Q_OS_WIN
    if (!QTest::qWaitForWindowExposed(m_mainWindow.data())) {
        QSKIP("Window not exposed on Windows, probably running in a headless CI environment.");
    }
#else
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
#endif
    QVERIFY(m_mainWindow->isVisible());
    QTRY_VERIFY_WITH_TIMEOUT(QApplication::activeWindow() != nullptr, 100);

    QAction *replaceLocationAction = m_mainWindow->actionCollection()->action(QStringLiteral("replace_location"));
    replaceLocationAction->trigger();
    QVERIFY(m_mainWindow->activeViewContainer()->urlNavigator()->isAncestorOf(QApplication::focusWidget()));
    replaceLocationAction->trigger();
    QVERIFY(m_mainWindow->activeViewContainer()->view()->hasFocus());

    QAction *editableLocationAction = m_mainWindow->actionCollection()->action(QStringLiteral("editable_location"));
    editableLocationAction->trigger();
    QVERIFY(m_mainWindow->activeViewContainer()->urlNavigator()->isAncestorOf(QApplication::focusWidget()));
    QVERIFY(m_mainWindow->activeViewContainer()->urlNavigator()->isUrlEditable());
    editableLocationAction->trigger();
    QVERIFY(!m_mainWindow->activeViewContainer()->urlNavigator()->isUrlEditable());

    replaceLocationAction->trigger();
    QVERIFY(m_mainWindow->activeViewContainer()->urlNavigator()->isAncestorOf(QApplication::focusWidget()));

    // Pressing Escape multiple times should eventually move the focus back to the active view.
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Escape); // Focus might not go the view yet because it toggles the editable state of the location bar.
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Escape);
    QVERIFY(m_mainWindow->activeViewContainer()->view()->hasFocus());
}

void DolphinMainWindowTest::testFocusPlacesPanel()
{
    m_mainWindow->openDirectories({QUrl::fromLocalFile(QDir::homePath())}, false);
    m_mainWindow->show();
#ifdef Q_OS_WIN
    if (!QTest::qWaitForWindowExposed(m_mainWindow.data())) {
        QSKIP("Window not exposed on Windows, probably running in a headless CI environment.");
    }
#else
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
#endif
    QVERIFY(m_mainWindow->isVisible());
    m_mainWindow->windowHandle()->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(m_mainWindow.data()));

    QWidget *placesPanel = reinterpret_cast<QWidget *>(m_mainWindow->m_placesPanel);
    QAction *showPlacesPanelAction = m_mainWindow->actionCollection()->action(QStringLiteral("show_places_panel"));
    if (!showPlacesPanelAction->isChecked()) {
        showPlacesPanelAction->trigger();
        // trigger() moves focus to the panel; restore it so the test starts from a defined state.
        m_mainWindow->activeViewContainer()->view()->setFocus();
    }
    QVERIFY2(QTest::qWaitFor(
                 [&]() {
                     return placesPanel && placesPanel->isVisible() && placesPanel->width() > 0 && placesPanel->height() > 0;
                 },
                 5000),
             "The test couldn't be initialised properly. The places panel should be visible.");

    QAction *focusPlacesPanelAction = m_mainWindow->actionCollection()->action(QStringLiteral("focus_places_panel"));

    focusPlacesPanelAction->trigger();
    QVERIFY(placesPanel->hasFocus());

    focusPlacesPanelAction->trigger();
    QVERIFY2(m_mainWindow->activeViewContainer()->isAncestorOf(QApplication::focusWidget()),
             "Triggering focus_places_panel while the panel already has focus should return the focus to the view.");

    focusPlacesPanelAction->trigger();
    QVERIFY(placesPanel->hasFocus());

    showPlacesPanelAction->trigger();
    QVERIFY(!placesPanel->isVisible());
    QVERIFY2(m_mainWindow->activeViewContainer()->isAncestorOf(QApplication::focusWidget()),
             "Hiding the Places panel while it has focus should return the focus to the view.");

    showPlacesPanelAction->trigger();
    QVERIFY(placesPanel->isVisible());
    QVERIFY2(placesPanel->hasFocus(), "Enabling the Places panel should move keyboard focus there.");

    /// Test that activating a place always moves focus to the view.
    QTest::keyClick(QApplication::focusWidget(), Qt::Key::Key_Enter);
    QVERIFY2(m_mainWindow->activeViewContainer()->isAncestorOf(QApplication::focusWidget()),
             "Activating a place should move focus to the view that loads that place.");

    focusPlacesPanelAction->trigger();
    QVERIFY(placesPanel->hasFocus());

    QTest::keyClick(QApplication::focusWidget(), Qt::Key::Key_Enter);
    QVERIFY2(m_mainWindow->activeViewContainer()->isAncestorOf(QApplication::focusWidget()),
             "Activating a place should move focus to the view even if the view already has that place loaded.");
}

void DolphinMainWindowTest::testFocusOtherView()
{
    m_mainWindow->openDirectories({QUrl::fromLocalFile(QDir::homePath())}, false);
    m_mainWindow->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
    QVERIFY(m_mainWindow->isVisible());
    QTRY_VERIFY_WITH_TIMEOUT(QApplication::activeWindow() != nullptr, 100);

    QAction *const focusOtherViewAction = m_mainWindow->actionCollection()->action(QStringLiteral("focus_inactive_split_view"));

    /** Triggering the "Focus Other View" action when there is no other view should create such a view and focus it. */
    QVERIFY(!m_mainWindow->m_tabWidget->currentTabPage()->splitViewEnabled());
    const DolphinViewContainer *const previouslyActiveView = m_mainWindow->activeViewContainer();
    QVERIFY(previouslyActiveView->isAncestorOf(QApplication::focusWidget()));
    focusOtherViewAction->trigger();
    QVERIFY(m_mainWindow->m_tabWidget->currentTabPage()->splitViewEnabled());
    QVERIFY(!previouslyActiveView->isAncestorOf(QApplication::focusWidget()));

    const DolphinViewContainer *const otherView = m_mainWindow->activeViewContainer();
    QVERIFY(previouslyActiveView != otherView);
    QVERIFY(otherView->isAncestorOf(QApplication::focusWidget()));

    /** "Focus Other View" and "Split" have the same behaviour when there is only one view. Make sure their default keyboard shortcuts stay similar. */
    QVERIFY(focusOtherViewAction->shortcut().toString().contains(m_mainWindow->actionCollection()->action(QStringLiteral("split_view"))->shortcut().toString())
            || focusOtherViewAction->shortcut().toString().contains(
                m_mainWindow->actionCollection()->action(QStringLiteral("split_view_menu"))->shortcut().toString()));

    /** Test the typical usage of "Focus Other View" */
    QVERIFY(previouslyActiveView != otherView);
    QVERIFY(otherView->isAncestorOf(QApplication::focusWidget()));
    focusOtherViewAction->trigger();
    QVERIFY(previouslyActiveView->isAncestorOf(QApplication::focusWidget()));
    focusOtherViewAction->trigger();
    QVERIFY(otherView->isAncestorOf(QApplication::focusWidget()));
    focusOtherViewAction->trigger();
    QVERIFY(previouslyActiveView->isAncestorOf(QApplication::focusWidget()));
}

/**
 * The places panel will resize itself if any of the other widgets requires too much horizontal space
 * but a user never wants the size of the places panel to change unless they resized it themselves explicitly.
 */
void DolphinMainWindowTest::testPlacesPanelWidthResistance()
{
    m_mainWindow->openDirectories({QUrl::fromLocalFile(QDir::homePath())}, false);
    m_mainWindow->show();
    m_mainWindow->resize(800, m_mainWindow->height()); // make sure the size is sufficient so a places panel resize shouldn't be necessary.
#ifdef Q_OS_WIN
    if (!QTest::qWaitForWindowExposed(m_mainWindow.data())) {
        QSKIP("Window not exposed on Windows, probably running in a headless CI environment.");
    }
#else
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
#endif
    QVERIFY(m_mainWindow->isVisible());

    QWidget *placesPanel = reinterpret_cast<QWidget *>(m_mainWindow->m_placesPanel);
    // ensure panel is visible even in a fresh env without a saved session.
    {
        QAction *showPlacesPanelAction = m_mainWindow->actionCollection()->action(QStringLiteral("show_places_panel"));
        if (!showPlacesPanelAction->isChecked()) {
            showPlacesPanelAction->trigger();
        }
    }
    QVERIFY2(QTest::qWaitFor(
                 [&]() {
                     return placesPanel && placesPanel->isVisible() && placesPanel->width() > 0;
                 },
                 5000),
             "The test couldn't be initialised properly. The places panel should be visible.");
    QApplication::processEvents();
    const int initialPlacesPanelWidth = placesPanel->width();

    m_mainWindow->actionCollection()->action(QStringLiteral("split_view"))->trigger(); // enable split view (starts animation)
    QApplication::processEvents();
    QCOMPARE(placesPanel->width(), initialPlacesPanelWidth);

    m_mainWindow->actionCollection()->action(QStringLiteral("show_filter_bar"))->trigger();
    QCOMPARE(placesPanel->width(), initialPlacesPanelWidth);

    // Make all selection mode bars appear and test for each that this doesn't affect the places panel's width.
    // One of the bottom bars (SelectionMode::BottomBar::GeneralContents) only shows up when at least one item is selected so we do that before we begin
    // iterating.
    m_mainWindow->actionCollection()->action(KStandardAction::name(KStandardAction::SelectAll))->trigger();
    for (int selectionModeStates = SelectionMode::BottomBar::CopyContents; selectionModeStates != SelectionMode::BottomBar::RenameContents;
         selectionModeStates++) {
        const auto contents = static_cast<SelectionMode::BottomBar::Contents>(selectionModeStates);
        m_mainWindow->slotSetSelectionMode(true, contents);
        QApplication::processEvents(); // give time for a paint/resize
        QCOMPARE(placesPanel->width(), initialPlacesPanelWidth);
    }

    m_mainWindow->actionCollection()->action(KStandardAction::name(KStandardAction::Find))->trigger();
    QCOMPARE(placesPanel->width(), initialPlacesPanelWidth);

#if HAVE_BALOO
    m_mainWindow->actionCollection()->action(QStringLiteral("show_information_panel"))->setChecked(true); // toggle visible
    QCOMPARE(placesPanel->width(), initialPlacesPanelWidth);
#endif

#if HAVE_TERMINAL
    m_mainWindow->actionCollection()->action(QStringLiteral("show_terminal_panel"))->setChecked(true); // toggle visible
    QCOMPARE(placesPanel->width(), initialPlacesPanelWidth);
#endif

    m_mainWindow->actionCollection()->action(QStringLiteral("split_view"))->trigger(); // disable split view (starts animation)
    QCOMPARE(placesPanel->width(), initialPlacesPanelWidth);

#if HAVE_BALOO
    m_mainWindow->actionCollection()->action(QStringLiteral("show_information_panel"))->trigger(); // toggle invisible
    QCOMPARE(placesPanel->width(), initialPlacesPanelWidth);
#endif

#if HAVE_TERMINAL
    m_mainWindow->actionCollection()->action(QStringLiteral("show_terminal_panel"))->trigger(); // toggle invisible
    QCOMPARE(placesPanel->width(), initialPlacesPanelWidth);
#endif

    m_mainWindow->showMaximized();
    QCOMPARE(placesPanel->width(), initialPlacesPanelWidth);

    QApplication::processEvents(); // animations disabled via disableAnimations() in initTestCase()
    QCOMPARE(placesPanel->width(), initialPlacesPanelWidth);
}

void DolphinMainWindowTest::testGoActions()
{
    QScopedPointer<TestDir> testDir{new TestDir()};
    testDir->createDir("a");
    testDir->createDir("b");
    testDir->createDir("b/b-1");
    testDir->createFile("b/b-2");
    testDir->createDir("c");
    const QUrl childDirUrl(QDir::cleanPath(testDir->url().toString() + "/b"));
    m_mainWindow->openDirectories({childDirUrl}, false); // Open "b" dir
    m_mainWindow->show();
#ifdef Q_OS_WIN
    if (!QTest::qWaitForWindowExposed(m_mainWindow.data())) {
        QSKIP("Window not exposed on Windows, probably running in a headless CI environment.");
    }
#else
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
#endif
    QVERIFY(m_mainWindow->isVisible());
    QVERIFY(!m_mainWindow->actionCollection()->action(KStandardAction::name(KStandardAction::Forward))->isEnabled());

    m_mainWindow->actionCollection()->action(KStandardAction::name(KStandardAction::Up))->trigger();
    /**
     * Now, after going "up" in the file hierarchy (to "testDir"), the folder one has emerged from ("b") should have keyboard focus.
     * This is especially important when a user wants to peek into multiple folders in quick succession.
     */
    QSignalSpy spyDirectoryLoadingCompleted(m_mainWindow->m_activeViewContainer->view(), &DolphinView::directoryLoadingCompleted);
    QVERIFY(spyDirectoryLoadingCompleted.wait());
    QVERIFY(QTest::qWaitFor([&]() {
        return !m_mainWindow->actionCollection()->action(QStringLiteral("stop"))->isEnabled();
    })); // "Stop" command should be disabled because it finished loading
    const QUrl parentDirUrl = m_mainWindow->activeViewContainer()->url();
    QVERIFY(parentDirUrl != childDirUrl);

    auto currentItemUrl = [this]() {
        const int currentIndex = m_mainWindow->m_activeViewContainer->view()->m_container->controller()->selectionManager()->currentItem();
        const KFileItem currentItem = m_mainWindow->m_activeViewContainer->view()->m_model->fileItem(currentIndex);
        return currentItem.url();
    };

    QTRY_COMPARE(currentItemUrl(), childDirUrl); // The item we just emerged from should now have keyboard focus.
    QCOMPARE(m_mainWindow->m_activeViewContainer->view()->selectedItems().count(), 1); // …and it should be selected, too.
    // Pressing arrow keys should not only move the keyboard focus but also select the item.
    // We press "Down" to select "c" below and then "Up" so the folder "b" we just emerged from is selected for the first time.
    m_mainWindow->actionCollection()->action(QStringLiteral("compact"))->trigger();
    QTest::keyClick(m_mainWindow->activeViewContainer()->view()->m_container, Qt::Key::Key_Down, Qt::NoModifier);
    QCOMPARE(m_mainWindow->m_activeViewContainer->view()->selectedItems().count(), 1);
    QVERIFY2(currentItemUrl() != childDirUrl, "The current item didn't change after pressing the 'Down' key.");
    QTest::keyClick(m_mainWindow->activeViewContainer()->view()->m_container, Qt::Key::Key_Up, Qt::NoModifier);
    QCOMPARE(m_mainWindow->m_activeViewContainer->view()->selectedItems().count(), 1);
    QCOMPARE(currentItemUrl(), childDirUrl); // After pressing 'Down' and then 'Up' we should be back where we were.

    // Enter the child folder "b".
    QTest::keyClick(m_mainWindow->activeViewContainer()->view()->m_container, Qt::Key::Key_Enter, Qt::NoModifier);
    QVERIFY(spyDirectoryLoadingCompleted.wait());
    QCOMPARE(m_mainWindow->activeViewContainer()->url(), childDirUrl);
    QVERIFY(m_mainWindow->isUrlOpen(childDirUrl.toString()));

    // Go back to the parent folder.
    m_mainWindow->actionCollection()->action(KStandardAction::name(KStandardAction::Back))->trigger();
    QVERIFY(spyDirectoryLoadingCompleted.wait());
    QCOMPARE(m_mainWindow->activeViewContainer()->url(), parentDirUrl);
    QVERIFY(m_mainWindow->isUrlOpen(parentDirUrl.toString()));
    // Going 'Back' means that the view should be in the same state it was in when we left.
    QTRY_COMPARE(currentItemUrl(), childDirUrl); // The item we last interacted with in this location should still have keyboard focus.
    QCOMPARE(m_mainWindow->m_activeViewContainer->view()->selectedItems().count(), 1);
    QCOMPARE(m_mainWindow->m_activeViewContainer->view()->selectedItems().constFirst().url(), childDirUrl); // It should still be selected.

    // Open a new tab for the "b" child dir and verify that this doesn't interfere with anything.
    QTest::keyClick(m_mainWindow->activeViewContainer()->view()->m_container, Qt::Key::Key_Enter, Qt::ControlModifier); // Open new inactive tab
    QVERIFY(m_mainWindow->m_tabWidget->count() == 2);
    QCOMPARE(m_mainWindow->activeViewContainer()->url(), parentDirUrl);
    QVERIFY(m_mainWindow->isUrlOpen(parentDirUrl.toString()));
    QVERIFY(!m_mainWindow->actionCollection()->action(QStringLiteral("undo_close_tab"))->isEnabled());

    // Go forward to the child folder.
    m_mainWindow->actionCollection()->action(KStandardAction::name(KStandardAction::Forward))->trigger();
    QVERIFY(spyDirectoryLoadingCompleted.wait());
    QCOMPARE(m_mainWindow->activeViewContainer()->url(), childDirUrl);
    QCOMPARE(m_mainWindow->m_activeViewContainer->view()->selectedItems().count(), 0); // There was no action in this view yet that would warrant a selection.
    QCOMPARE(currentItemUrl(), QUrl(QDir::cleanPath(testDir->url().toString() + "/b/b-1"))); // The first item in the view should have keyboard focus.

    // Press the 'Down' key in the child folder.
    QTest::keyClick(m_mainWindow->activeViewContainer()->view()->m_container, Qt::Key::Key_Down, Qt::NoModifier);
    // The second item in the view should have keyboard focus and be selected.
    const QUrl secondItemInChildFolderUrl{QDir::cleanPath(testDir->url().toString() + "/b/b-2")};
    QCOMPARE(currentItemUrl(), secondItemInChildFolderUrl);
    QCOMPARE(m_mainWindow->m_activeViewContainer->view()->selectedItems().count(), 1);
    QCOMPARE(m_mainWindow->m_activeViewContainer->view()->selectedItems().constFirst().url(), secondItemInChildFolderUrl);

    // Go back to the parent folder and then re-enter the child folder.
    m_mainWindow->actionCollection()->action(KStandardAction::name(KStandardAction::Back))->trigger();
    QVERIFY(spyDirectoryLoadingCompleted.wait());
    m_mainWindow->actionCollection()->action(KStandardAction::name(KStandardAction::Forward))->trigger();
    QVERIFY(spyDirectoryLoadingCompleted.wait());
    QCOMPARE(m_mainWindow->activeViewContainer()->url(), childDirUrl);
    // The state of the view should be identical to how it was before we triggered "Back" and then "Forward".
    QTRY_COMPARE(currentItemUrl(), secondItemInChildFolderUrl);
    QCOMPARE(m_mainWindow->m_activeViewContainer->view()->selectedItems().count(), 1);
    QCOMPARE(m_mainWindow->m_activeViewContainer->view()->selectedItems().constFirst().url(), secondItemInChildFolderUrl);

    // Go back to the parent folder.
    m_mainWindow->actionCollection()->action(KStandardAction::name(KStandardAction::Back))->trigger();
    QVERIFY(spyDirectoryLoadingCompleted.wait());
    QCOMPARE(m_mainWindow->activeViewContainer()->url(), parentDirUrl);
    QVERIFY(m_mainWindow->isUrlOpen(parentDirUrl.toString()));

    // Close current tab and see if the "go" actions are correctly disabled in the remaining tab that was never active until now and shows the "b" dir
    m_mainWindow->actionCollection()->action(KStandardAction::name(KStandardAction::Close))->trigger(); // Close current tab
    QVERIFY(m_mainWindow->m_tabWidget->count() == 1);
    QCOMPARE(m_mainWindow->activeViewContainer()->url(), childDirUrl);
    QCOMPARE(m_mainWindow->m_activeViewContainer->view()->selectedItems().count(), 0); // There was no action in this tab yet that would warrant a selection.
    QVERIFY(!m_mainWindow->actionCollection()->action(KStandardAction::name(KStandardAction::Back))->isEnabled());
    QVERIFY(!m_mainWindow->actionCollection()->action(KStandardAction::name(KStandardAction::Forward))->isEnabled());
    QVERIFY(m_mainWindow->actionCollection()->action(QStringLiteral("undo_close_tab"))->isEnabled());
}

void DolphinMainWindowTest::testOpenFiles()
{
    QScopedPointer<TestDir> testDir{new TestDir()};
    QString testDirUrl(QDir::cleanPath(testDir->url().toString()));
    testDir->createDir("a");
    testDir->createDir("a/b");
    testDir->createDir("a/b/c");
    testDir->createDir("a/b/c/d");
    m_mainWindow->openDirectories({testDirUrl}, false);
    m_mainWindow->show();

    // We only see the unselected "a" folder in the test dir. There are no other tabs.
    QVERIFY(m_mainWindow->isUrlOpen(testDirUrl));
    QVERIFY(m_mainWindow->isItemVisibleInAnyView(testDirUrl + "/a"));
    QVERIFY(!m_mainWindow->isUrlOpen(testDirUrl + "/a"));
    QVERIFY(!m_mainWindow->isItemVisibleInAnyView(testDirUrl + "/a/b"));
    QCOMPARE(m_mainWindow->m_tabWidget->count(), 1);
    QCOMPARE(m_mainWindow->m_tabWidget->currentIndex(), 0);
    QCOMPARE(m_mainWindow->m_activeViewContainer->view()->selectedItems().count(), 0);

    // "a" is already in view, so "opening" "a" should simply select it without opening a new tab.
    m_mainWindow->openFiles({testDirUrl + "/a"}, false);
    QTRY_COMPARE(m_mainWindow->m_activeViewContainer->view()->selectedItems().count(), 1);
    QCOMPARE(m_mainWindow->m_tabWidget->count(), 1);
    QVERIFY(m_mainWindow->isItemVisibleInAnyView(testDirUrl + "/a"));

    // "b" is not in view, so "opening" "b" should open a new active tab of the parent folder "a" and select "b" there.
    m_mainWindow->openFiles({testDirUrl + "/a/b"}, false);
    QTRY_VERIFY(m_mainWindow->isUrlOpen(testDirUrl + "/a"));
    QCOMPARE(m_mainWindow->m_tabWidget->count(), 2);
    QCOMPARE(m_mainWindow->m_tabWidget->currentIndex(), 1);
    QTRY_VERIFY(m_mainWindow->isItemVisibleInAnyView(testDirUrl + "/a/b"));
    QVERIFY2(!m_mainWindow->isUrlOpen(testDirUrl + "/a/b"), "The directory b is supposed to be visible but not open in its own tab.");
    QTRY_COMPARE(m_mainWindow->m_activeViewContainer->view()->selectedItems().count(), 1);

    QVERIFY(m_mainWindow->isUrlOpen(testDirUrl));
    QVERIFY(m_mainWindow->isItemVisibleInAnyView(testDirUrl + "/a"));
    // "a" is still in view in the first tab, so "opening" "a" should switch to the first tab and select "a" there.
    m_mainWindow->openFiles({testDirUrl + "/a"}, false);
    QCOMPARE(m_mainWindow->m_tabWidget->count(), 2);
    QCOMPARE(m_mainWindow->m_tabWidget->currentIndex(), 0);
    QVERIFY(m_mainWindow->isUrlOpen(testDirUrl));
    QVERIFY(m_mainWindow->isUrlOpen(testDirUrl + "/a"));

    // Directory "a" is already open in the second tab in which "b" is selected, so opening the directory "a" should switch to that tab.
    m_mainWindow->openDirectories({testDirUrl + "/a"}, false);
    QCOMPARE(m_mainWindow->m_tabWidget->count(), 2);
    QCOMPARE(m_mainWindow->m_tabWidget->currentIndex(), 1);

    // In the details view mode directories can be expanded, which changes if openFiles() needs to open a new tab or not to open a file.
    m_mainWindow->actionCollection()->action(QStringLiteral("details"))->trigger();
    QTRY_VERIFY(m_mainWindow->activeViewContainer()->view()->itemsExpandable());

    // Expand the already selected "b" with the right arrow key. This should make "c" visible.
    QVERIFY2(!m_mainWindow->isItemVisibleInAnyView(testDirUrl + "/a/b/c"), "The parent folder wasn't expanded yet, so c shouldn't be visible.");
    QTest::keyClick(m_mainWindow->activeViewContainer()->view()->m_container, Qt::Key::Key_Right);
    QTRY_VERIFY(m_mainWindow->isItemVisibleInAnyView(testDirUrl + "/a/b/c"));
    QVERIFY2(!m_mainWindow->isUrlOpen(testDirUrl + "/a/b"), "b is supposed to be expanded, however it shouldn't be open in its own tab.");
    QVERIFY(m_mainWindow->isUrlOpen(testDirUrl + "/a"));

    // Switch to first tab by opening it even though it is already open.
    m_mainWindow->openDirectories({testDirUrl}, false);
    QCOMPARE(m_mainWindow->m_tabWidget->count(), 2);
    QCOMPARE(m_mainWindow->m_tabWidget->currentIndex(), 0);

    // "c" is in view in the second tab because "b" is expanded there, so "opening" "c" should switch to that tab and select "c" there.
    m_mainWindow->openFiles({testDirUrl + "/a/b/c"}, false);
    QCOMPARE(m_mainWindow->m_tabWidget->count(), 2);
    QCOMPARE(m_mainWindow->m_tabWidget->currentIndex(), 1);
    QTRY_COMPARE(m_mainWindow->m_activeViewContainer->view()->selectedItems().count(), 1);
    QVERIFY(m_mainWindow->isUrlOpen(testDirUrl));
    QVERIFY(m_mainWindow->isUrlOpen(testDirUrl + "/a"));

    // Opening the directory "c" on the other hand will open it in a new tab even though it is already visible in the view
    // because openDirecories() and openFiles() serve different purposes. One opens views at urls, the other selects files within views.
    m_mainWindow->openDirectories({testDirUrl + "/a/b/c/d", testDirUrl + "/a/b/c"}, true);
    QCOMPARE(m_mainWindow->m_tabWidget->count(), 3);
    QCOMPARE(m_mainWindow->m_tabWidget->currentIndex(), 2);
    QVERIFY(m_mainWindow->m_tabWidget->currentTabPage()->splitViewEnabled());
    QVERIFY(m_mainWindow->isItemVisibleInAnyView(testDirUrl + "/a/b/c")); // It should still be visible in the second tab.
    QTRY_COMPARE(m_mainWindow->m_activeViewContainer->view()->selectedItems().count(), 0);
    QVERIFY(m_mainWindow->isUrlOpen(testDirUrl + "/a/b/c/d"));
    QVERIFY(m_mainWindow->isUrlOpen(testDirUrl + "/a/b/c"));

    // "c" is in view in the second tab because "b" is expanded there,
    // so "opening" "c" should switch to that tab even though "c" as a directory is open in the current tab.
    m_mainWindow->openFiles({testDirUrl + "/a/b/c"}, false);
    QCOMPARE(m_mainWindow->m_tabWidget->count(), 3);
    QCOMPARE(m_mainWindow->m_tabWidget->currentIndex(), 1);
    QVERIFY2(m_mainWindow->isItemVisibleInAnyView(testDirUrl + "/a/b/c/d"), "It should be visible in the secondary view of the third tab.");

    // Select "b" and un-expand it with the left arrow key. This should make "c" invisible.
    m_mainWindow->openFiles({testDirUrl + "/a/b"}, false);
    QTest::keyClick(m_mainWindow->activeViewContainer()->view()->m_container, Qt::Key::Key_Left);
    QTRY_VERIFY(!m_mainWindow->isItemVisibleInAnyView(testDirUrl + "/a/b/c"));

    // "d" is in view in the third tab in the secondary view, so "opening" "d" should select that view.
    m_mainWindow->openFiles({testDirUrl + "/a/b/c/d"}, false);
    QCOMPARE(m_mainWindow->m_tabWidget->count(), 3);
    QCOMPARE(m_mainWindow->m_tabWidget->currentIndex(), 2);
    QVERIFY(m_mainWindow->m_tabWidget->currentTabPage()->secondaryViewContainer()->isActive());
    QTRY_COMPARE(m_mainWindow->m_activeViewContainer->view()->selectedItems().count(), 1);
}

void DolphinMainWindowTest::testOpenFilesAtStartupInSplitView_data()
{
    QTest::addColumn<QStringList>("files");

    QTest::newRow("one file") << QStringList{QStringLiteral("a/file")};
    QTest::newRow("files in two folders") << QStringList{QStringLiteral("a/file"), QStringLiteral("b/other")};
}

/**
 * Starting Dolphin with --select in split view mode opens the parent folders of the files and selects the files.
 * This replays the calls main() makes when the session is not restored. BUG: 526529
 */
void DolphinMainWindowTest::testOpenFilesAtStartupInSplitView()
{
    QFETCH(QStringList, files);

    // New tabs read this global setting, so restore it even when the test aborts early.
    // Saving emits splitViewAtStartupChanged(), which would split the views of the window, so it is saved with signals blocked.
    const int splitViewBefore = GeneralSettings::splitViewAtStartup();
    auto restoreSplitView = qScopeGuard([splitViewBefore] {
        GeneralSettings::setSplitViewAtStartup(splitViewBefore);
        const QSignalBlocker blocker(GeneralSettings::self());
        GeneralSettings::self()->save();
    });
    GeneralSettings::setSplitViewAtStartup(GeneralSettings::EnumSplitViewAtStartup::AlwaysSplit);

    QScopedPointer<TestDir> testDir{new TestDir()};
    testDir->createFiles(files);
    QList<QUrl> urls;
    for (const QString &file : std::as_const(files)) {
        urls.append(QUrl::fromLocalFile(testDir->url().toLocalFile() + QLatin1Char('/') + file));
    }

    // main() duplicates a single url so that split view has one for each view.
    if (urls.size() < 2) {
        urls.append(urls.last());
    }

    m_mainWindow->openFiles(urls, true);
    m_mainWindow->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
    m_mainWindow->openFiles(urls, true);

    QCOMPARE(m_mainWindow->m_tabWidget->count(), 1);
    const DolphinTabPage *tabPage = m_mainWindow->findChild<DolphinTabWidget *>(QStringLiteral("tabWidget"))->currentTabPage();
    QVERIFY(tabPage->splitViewEnabled());

    // Each view shows the parent folder of one file and has that file selected.
    const QList<DolphinViewContainer *> containers{tabPage->primaryViewContainer(), tabPage->secondaryViewContainer()};
    for (int i = 0; i < containers.size(); ++i) {
        const QUrl &file = urls.at(i);
        QCOMPARE(containers.at(i)->url(), file.adjusted(QUrl::RemoveFilename | QUrl::StripTrailingSlash));
        QTRY_COMPARE(containers.at(i)->view()->selectedItems().count(), 1);
        QCOMPARE(containers.at(i)->view()->selectedItems().constFirst().url(), file);
    }
}

void DolphinMainWindowTest::testDoubleClickViewBackgroundCustomCommand()
{
    QScopedPointer<TestDir> testDir{new TestDir()};
    const QString folderName = QStringLiteral("it's \"a\" $folder");
    testDir->createDir(folderName);
    const QString folderPath = testDir->url().toLocalFile() + QLatin1Char('/') + folderName;
    m_mainWindow->openDirectories({QUrl::fromLocalFile(folderPath)}, false);
    m_mainWindow->show();
    QTRY_COMPARE(m_mainWindow->activeViewContainer()->url(), QUrl::fromLocalFile(folderPath));

    GeneralSettings::setDoubleClickViewAction(customCommand);
    GeneralSettings::setDoubleClickViewCustomAction(QStringLiteral("touch {path}/marker"));

    // {path} is replaced by the current folder as one argument, whatever characters its name holds.
    m_mainWindow->slotDoubleClickViewBackground(Qt::LeftButton);
    QTRY_VERIFY(QFile::exists(folderPath + QStringLiteral("/marker")));

    // A command that already has {path} in quotes gets the same folder.
    GeneralSettings::setDoubleClickViewCustomAction(QStringLiteral("touch \"{path}\"/quoted-marker"));
    m_mainWindow->slotDoubleClickViewBackground(Qt::LeftButton);
    QTRY_VERIFY(QFile::exists(folderPath + QStringLiteral("/quoted-marker")));

    GeneralSettings::setDoubleClickViewAction(QStringLiteral("edit_select_all"));
    GeneralSettings::setDoubleClickViewCustomAction(QString());
}

void DolphinMainWindowTest::testOpenFilesInColumns()
{
    QScopedPointer<TestDir> testDir{new TestDir()};
    const QString testDirUrl(QDir::cleanPath(testDir->url().toString()));
    testDir->createDir("a/b");
    m_mainWindow->openDirectories({testDirUrl}, false);
    m_mainWindow->show();
    QAction *previousMode = nullptr;
    for (const QString &mode : {QStringLiteral("icons"), QStringLiteral("compact"), QStringLiteral("details")}) {
        if (m_mainWindow->actionCollection()->action(mode)->isChecked()) {
            previousMode = m_mainWindow->actionCollection()->action(mode);
        }
    }
    QVERIFY(previousMode);
    m_mainWindow->actionCollection()->action(QStringLiteral("columns"))->trigger();
    QTRY_VERIFY(m_mainWindow->isItemVisibleInAnyView(testDirUrl + "/a"));
    auto view = [this] {
        return m_mainWindow->activeViewContainer()->view();
    };

    // The url of the columns view is the selected folder "a".
    m_mainWindow->openFiles({testDirUrl + "/a"}, false);
    QTRY_COMPARE(view()->url(), QUrl(testDirUrl + "/a"));

    // The url already shows "b", so the same tab selects "b" in the column of "a".
    m_mainWindow->openFiles({testDirUrl + "/a/b"}, false);
    QTRY_COMPARE(view()->url(), QUrl(testDirUrl + "/a/b"));
    QCOMPARE(m_mainWindow->m_tabWidget->count(), 1);
    QCOMPARE(view()->selectedItems().count(), 1);
    QCOMPARE(view()->selectedItems().constFirst().url(), QUrl(testDirUrl + "/a/b"));

    // The view mode is saved, and the next tests expect the previous one.
    previousMode->trigger();
}

void DolphinMainWindowTest::testAccessibilityTree()
{
    m_mainWindow->openDirectories({QUrl::fromLocalFile(QDir::homePath())}, false);
    // Wide enough for every button of the main toolbar, whatever the size of the screen.
    m_mainWindow->resize(1200, 600);
    m_mainWindow->show();
#ifdef Q_OS_WIN
    if (!QTest::qWaitForWindowExposed(m_mainWindow.data())) {
        QSKIP("Window not exposed on Windows, probably running in a headless CI environment.");
    }
#else
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
#endif
    QVERIFY(m_mainWindow->isVisible());
    QTRY_VERIFY_WITH_TIMEOUT(QApplication::activeWindow() != nullptr, 100);

    QAccessibleInterface *accessibleInterfaceOfMainWindow = QAccessible::queryAccessibleInterface(m_mainWindow.get());
    Q_ASSERT(accessibleInterfaceOfMainWindow);

    /// Test the accessibility of objects while traversing forwards (Tab key) and backwards (Shift+Tab).
    int testedObjectsSizeAfterTraversingForwards = 0;
    for (int i = 0; i < 2; i++) {
        std::tuple<Qt::Key, Qt::KeyboardModifier> focusChainTraversalKeyCombination = {Qt::Key::Key_Tab, Qt::NoModifier};
        if (i) {
            focusChainTraversalKeyCombination = {Qt::Key::Key_Tab, Qt::ShiftModifier};
        }

        /// @see firstNamedAncestor below.
        QAccessibleInterface *firstNamedAncestorOfPreviousIteration = nullptr;

        /// Perform accessibility checks for every object that gets focus. Focus will be changed using the focusChainTraversalKeyCombination.
        std::set<const QObject *> testedObjects; // Makes sure we stop testing when we arrive at an item that was already tested.
        while (qApp->focusObject() && !testedObjects.count(qApp->focusObject())) {
            const auto currentlyFocusedObject = qApp->focusObject();
            const QAccessibleInterface *accessibleIntefaceOfCurrentlyFocusedObject = QAccessible::queryAccessibleInterface(currentlyFocusedObject);
            QVERIFY(accessibleIntefaceOfCurrentlyFocusedObject);

            /// Test that each object reachable by Tab or Shift+Tab has at least some accessible information. Objects without any accessible information
            /// are even less useful to accessibility software users than unlabeled buttons are e.g. to sighted users, because unlabeled buttons at least
            /// convey some information through their placement and icon.
            if (currentlyFocusedObject != m_mainWindow->m_activeViewContainer->view()->m_container) { // Skip the custom container widget which has no
                                                                                                      // accessible name on purpose.
                /**
                 * The first ancestor with an accessible name is interesting because it is sometimes used to identify an object if the object itself has no
                 * name. We keep it in mind to check if two subsequent objects without a name can at least be told apart by their first named ancestor.
                 */
                QAccessibleInterface *firstNamedAncestor = accessibleIntefaceOfCurrentlyFocusedObject->parent();
                while (firstNamedAncestor) {
                    if (!firstNamedAncestor->text(QAccessible::Name).isEmpty()) {
                        break;
                    }
                    firstNamedAncestor = firstNamedAncestor->parent();
                }
                QTRY_VERIFY2(!accessibleIntefaceOfCurrentlyFocusedObject->text(QAccessible::Name).isEmpty()
                                 || (firstNamedAncestor && firstNamedAncestor != firstNamedAncestorOfPreviousIteration),
                             qPrintable(QStringLiteral("%1's accessibleInterface does not have an accessible name and can not be distinguished from the object"
                                                       " that had focus previously. Please fix this. You can find this %1 within its parent %2.")
                                            .arg(currentlyFocusedObject->metaObject()->className())
                                            .arg(currentlyFocusedObject->parent()->metaObject()->className())));
                firstNamedAncestorOfPreviousIteration = firstNamedAncestor;
            }

            /// Test that each accessible interface has the main window as its parent.
            QAccessibleInterface *accessibleInterface = QAccessible::queryAccessibleInterface(currentlyFocusedObject);
            // The accessibleInterfaces of focused objects might themselves have children.
            // We go down that hierarchy as far as possible and then test the ancestor tree from there.
            // The menu of a tool button is a window of its own, with the application as its parent.
            while (accessibleInterface->childCount() > 0) {
                QAccessibleInterface *child = accessibleInterface->child(0);
                const auto *childWidget = qobject_cast<const QWidget *>(child->object());
                if (childWidget && childWidget->isWindow()) {
                    break;
                }
                accessibleInterface = child;
            }
            while (accessibleInterface != accessibleInterfaceOfMainWindow) {
                QVERIFY2(accessibleInterface,
                         qPrintable(QStringLiteral("%1's accessibleInterface or one of its accessible children doesn't have the main window as an ancestor.")
                                        .arg(currentlyFocusedObject->metaObject()->className())));
                accessibleInterface = accessibleInterface->parent();
            }

            testedObjects.insert(currentlyFocusedObject); // Add it to testedObjects so we won't test it again later.
            QTest::keyClick(m_mainWindow.get(), std::get<0>(focusChainTraversalKeyCombination), std::get<1>(focusChainTraversalKeyCombination));
            QVERIFY2(currentlyFocusedObject != qApp->focusObject(),
                     "The focus chain is broken. The focused object should have changed after pressing the focusChainTraversalKeyCombination.");
        }

        if (i == 0) {
            testedObjectsSizeAfterTraversingForwards = testedObjects.size();
        } else {
            QCOMPARE(testedObjects.size(), testedObjectsSizeAfterTraversingForwards); // The size after traversing backwards is different than
                                                                                      // after going forwards which is probably not intended.
        }
    }
    QCOMPARE_GE(testedObjectsSizeAfterTraversingForwards, 10); // The test did not reach many objects while using the Tab key to move through Dolphin. Did the
                                                               // test run correctly?
}

void DolphinMainWindowTest::testAutoSaveSession()
{
    m_mainWindow->openDirectories({QUrl::fromLocalFile(QDir::homePath())}, false);
    m_mainWindow->show();
#ifdef Q_OS_WIN
    if (!QTest::qWaitForWindowExposed(m_mainWindow.data())) {
        QSKIP("Window not exposed on Windows, probably running in a headless CI environment.");
    }
#else
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
#endif
    QVERIFY(m_mainWindow->isVisible());

    // Create config file
    KConfigGui::setSessionConfig(QStringLiteral(WHALE_COMPONENT), QStringLiteral(WHALE_COMPONENT));
    KConfig *config = KConfigGui::sessionConfig();
    m_mainWindow->saveGlobalProperties(config);
    m_mainWindow->savePropertiesInternal(config, 1);
    Dolphin::syncConfig(*config);

    // Setup watcher for config file changes
    const QString configFileName = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/" + KConfigGui::sessionConfig()->name();
    QFileSystemWatcher *configWatcher = new QFileSystemWatcher({configFileName}, this);
    QSignalSpy spySessionSaved(configWatcher, &QFileSystemWatcher::fileChanged);

    // Enable session autosave.
    m_mainWindow->setSessionAutoSaveEnabled(true);
    m_mainWindow->m_sessionSaveTimer->setInterval(200); // Lower the interval to speed up the testing

    // Open a new tab
    auto tabWidget = m_mainWindow->findChild<DolphinTabWidget *>("tabWidget");
    QVERIFY(tabWidget);
    tabWidget->openNewActivatedTab(QUrl::fromLocalFile(QDir::tempPath()));
    QCOMPARE(tabWidget->count(), 2);

    // Wait till a session save occurs
    QVERIFY(spySessionSaved.wait(60000));

    // Disable session autosave.
    m_mainWindow->setSessionAutoSaveEnabled(false);
}

/**
 * Saving a session with fewer tabs than the last one has to take the entries of the tabs that are
 * gone with it. Writing an entry replaces only that one key, so they would otherwise stay for good.
 */
void DolphinMainWindowTest::testSavingFewerTabsDropsTheOldEntries()
{
    m_mainWindow->openDirectories({QUrl::fromLocalFile(QDir::homePath())}, false);
    m_mainWindow->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));

    auto tabWidget = m_mainWindow->findChild<DolphinTabWidget *>("tabWidget");
    QVERIFY(tabWidget);
    tabWidget->openNewActivatedTab(QUrl::fromLocalFile(QDir::tempPath()));
    QCOMPARE(tabWidget->count(), 2);

    // A config of its own per run, so nothing is inherited from the last one.
    QTemporaryDir configDir;
    QVERIFY(configDir.isValid());
    KConfig config(configDir.filePath(QStringLiteral("sessionrc")), KConfig::SimpleConfig);
    KConfigGroup group = config.group(QStringLiteral("Session"));

    tabWidget->saveProperties(group);
    QCOMPARE(group.readEntry("Tab Count", 0), 2);
    QVERIFY(group.group(QStringLiteral("Tabs")).hasGroup(QStringLiteral("1")));

    tabWidget->closeTab(1);
    QCOMPARE(tabWidget->count(), 1);
    tabWidget->saveProperties(group);
    QCOMPARE(group.readEntry("Tab Count", 0), 1);
    QVERIFY(!group.group(QStringLiteral("Tabs")).hasGroup(QStringLiteral("1")));
}

/**
 * A tab restored from the session has to be created at the directory it will show, so that the url
 * restoreState() sets is the one the view already has and nothing is listed twice.
 */
void DolphinMainWindowTest::testRestoredTabIsCreatedAtItsUrl()
{
    const QUrl firstUrl = QUrl::fromLocalFile(QDir::homePath());
    const QUrl secondUrl = QUrl::fromLocalFile(QDir::tempPath());

    m_mainWindow->openDirectories({firstUrl}, false);
    m_mainWindow->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));

    auto tabWidget = m_mainWindow->findChild<DolphinTabWidget *>("tabWidget");
    QVERIFY(tabWidget);
    tabWidget->openNewActivatedTab(secondUrl);
    QCOMPARE(tabWidget->count(), 2);

    QTemporaryDir configDir;
    QVERIFY(configDir.isValid());
    KConfig config(configDir.filePath(QStringLiteral("sessionrc")), KConfig::SimpleConfig);
    KConfigGroup group = config.group(QStringLiteral("Session"));
    tabWidget->saveProperties(group);

    // The url of a tab is part of the saved session, so it is known before a tab is built.
    QCOMPARE(tabUrls(group, 0), QList<QUrl>({firstUrl}));
    QCOMPARE(tabUrls(group, 1), QList<QUrl>({secondUrl}));

    // Restoring into a widget that lost the second tab creates it at its own url.
    tabWidget->closeTab(1);
    QCOMPARE(tabWidget->count(), 1);
    tabWidget->readProperties(group);
    QCOMPARE(tabWidget->count(), 2);
    QCOMPARE(tabWidget->tabPageAt(0)->primaryViewContainer()->url(), firstUrl);
    QCOMPARE(tabWidget->tabPageAt(1)->primaryViewContainer()->url(), secondUrl);

    // The url it ends up at says nothing about where it started, since restoreState() sets it
    // either way. A tab created somewhere else and then moved leaves that first directory in its
    // history, so a history of one is what says it was never moved, and never listed twice.
    QCOMPARE(tabWidget->tabPageAt(1)->primaryViewContainer()->urlNavigatorInternalWithHistory()->historySize(), 1);
}

/**
 * Each view of a restored split tab has to be created at the directory that view will show.
 */
void DolphinMainWindowTest::testRestoredSplitTabIsCreatedAtBothUrls()
{
    const QUrl firstUrl = QUrl::fromLocalFile(QDir::homePath());
    const QUrl secondUrl = QUrl::fromLocalFile(QDir::tempPath());
    const QUrl thirdUrl = QUrl::fromLocalFile(QDir::rootPath());

    m_mainWindow->openDirectories({firstUrl}, false);
    m_mainWindow->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));

    auto tabWidget = m_mainWindow->findChild<DolphinTabWidget *>("tabWidget");
    QVERIFY(tabWidget);
    tabWidget->openNewActivatedTab(secondUrl, thirdUrl);
    QCOMPARE(tabWidget->count(), 2);
    QVERIFY(tabWidget->tabPageAt(1)->splitViewEnabled());

    QTemporaryDir configDir;
    QVERIFY(configDir.isValid());
    KConfig config(configDir.filePath(QStringLiteral("sessionrc")), KConfig::SimpleConfig);
    KConfigGroup group = config.group(QStringLiteral("Session"));
    tabWidget->saveProperties(group);

    // A split tab saves the url of each of its two views.
    QCOMPARE(tabUrls(group, 1), QList<QUrl>({secondUrl, thirdUrl}));

    tabWidget->closeTab(1);
    QCOMPARE(tabWidget->count(), 1);
    tabWidget->readProperties(group);
    QCOMPARE(tabWidget->count(), 2);

    const DolphinTabPage *restored = tabWidget->tabPageAt(1);
    QVERIFY(restored->splitViewEnabled());
    QCOMPARE(restored->primaryViewContainer()->url(), secondUrl);
    QCOMPARE(restored->secondaryViewContainer()->url(), thirdUrl);

    // A view created at the directory of the other one and then moved keeps that first directory
    // in its history, so a history of one entry is what says it was never moved.
    QCOMPARE(restored->secondaryViewContainer()->urlNavigatorInternalWithHistory()->historySize(), 1);
}

/**
 * A session saved while the urls were still part of the tab state has to restore its directories
 * all the same.
 */
void DolphinMainWindowTest::testOlderSessionStillRestoresItsUrls()
{
    const QUrl startUrl = QUrl::fromLocalFile(QDir::homePath());
    const QUrl savedUrl = QUrl::fromLocalFile(QDir::tempPath());

    m_mainWindow->openDirectories({startUrl}, false);
    m_mainWindow->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));

    auto tabWidget = m_mainWindow->findChild<DolphinTabWidget *>("tabWidget");
    QVERIFY(tabWidget);
    QCOMPARE(tabWidget->count(), 1);

    // A tab state of version 3, which carries the url of the primary view as its third field.
    QByteArray state;
    QDataStream stream(&state, QIODevice::WriteOnly);
    stream << quint32(3) << false << savedUrl << false;
    stream << quint32(1) << QUrl() << QList<QUrl>() << QPoint(0, 0) << QSet<QUrl>();
    stream << true << QByteArray() << int(0);

    QTemporaryDir configDir;
    QVERIFY(configDir.isValid());
    KConfig config(configDir.filePath(QStringLiteral("sessionrc")), KConfig::SimpleConfig);
    KConfigGroup group = config.group(QStringLiteral("Session"));
    group.writeEntry("Tab Count", 1);
    group.writeEntry("Active Tab Index", 0);
    group.writeEntry("Tab Data 0", state);

    tabWidget->readProperties(group);
    QCOMPARE(tabWidget->count(), 1);
    QCOMPARE(tabWidget->tabPageAt(0)->primaryViewContainer()->url(), savedUrl);

    // Saving it again writes the group of the tab and takes the entry that stood in its place.
    tabWidget->saveProperties(group);
    QVERIFY(group.group(QStringLiteral("Tabs")).hasGroup(QStringLiteral("0")));
    QVERIFY(!group.hasKey("Tab Data 0"));
    QCOMPARE(tabUrls(group, 0), QList<QUrl>({savedUrl}));
}

void DolphinMainWindowTest::testInlineRename()
{
    QScopedPointer<TestDir> testDir{new TestDir()};
    testDir->createFiles({"aaaa", "bbbb", "cccc", "dddd"});
    m_mainWindow->openDirectories({testDir->url()}, false);
    DolphinView *view = m_mainWindow->activeViewContainer()->view();
    QSignalSpy viewDirectoryLoadingCompletedSpy(view, &DolphinView::directoryLoadingCompleted);
    QSignalSpy itemsReorderedSpy(view->m_model, &KFileItemModel::itemsMoved);
    QSignalSpy modelDirectoryLoadingCompletedSpy(view->m_model, &KFileItemModel::directoryLoadingCompleted);

    m_mainWindow->show();
#ifdef Q_OS_WIN
    if (!QTest::qWaitForWindowExposed(m_mainWindow.data())) {
        QSKIP("Window not exposed on Windows, probably running in a headless CI environment.");
    }
#else
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
#endif
    QVERIFY(m_mainWindow->isVisible());

    QTRY_VERIFY_WITH_TIMEOUT(QApplication::activeWindow() != nullptr, 100);

    QVERIFY(viewDirectoryLoadingCompletedSpy.count() > 0 || viewDirectoryLoadingCompletedSpy.wait());
    QTest::qWait(500); // UNAVOIDABLE: view must be fully settled before inline rename sequence
    view->markUrlsAsSelected({QUrl(testDir->url().toString() + "/aaaa")});
    view->updateViewState();
    view->renameSelectedItems();
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Left);
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_E);
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Down);

    QVERIFY(itemsReorderedSpy.wait());
    QVERIFY(view->m_view->m_editingRole);
    KItemListWidget *widget = view->m_view->m_visibleItems.value(view->m_view->firstVisibleIndex());
    QVERIFY(!widget->editedRole().isEmpty());

    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Left);
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_A);
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Down);
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Down);
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Left);
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_A);
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Down);

    QVERIFY(itemsReorderedSpy.wait());
    QVERIFY(view->m_view->m_editingRole);
    widget = view->m_view->m_visibleItems.value(view->m_view->lastVisibleIndex());
    QVERIFY(!widget->editedRole().isEmpty());

    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Escape);
    QVERIFY(widget->isCurrent());
    view->m_model->refreshDirectory(testDir->url());
    QVERIFY(modelDirectoryLoadingCompletedSpy.wait());

    QCOMPARE(view->m_model->fileItem(0).name(), "abbbb");
    QCOMPARE(view->m_model->fileItem(1).name(), "adddd");
    QCOMPARE(view->m_model->fileItem(2).name(), "cccc");
    QCOMPARE(view->m_model->fileItem(3).name(), "eaaaa");
    QCOMPARE(view->m_model->count(), 4);
}

// Switching away from Dolphin while inline-renaming and then switching back must not lose focus
// to the Places panel or prevent keyboard navigation. BUG: 422686
void DolphinMainWindowTest::testInlineRenameAltTab()
{
    QScopedPointer<TestDir> testDir{new TestDir()};
    testDir->createFiles({"file1", "file2"});
    m_mainWindow->openDirectories({testDir->url()}, false);
    DolphinView *view = m_mainWindow->activeViewContainer()->view();
    QSignalSpy viewDirectoryLoadingCompletedSpy(view, &DolphinView::directoryLoadingCompleted);

    m_mainWindow->show();
#ifdef Q_OS_WIN
    if (!QTest::qWaitForWindowExposed(m_mainWindow.data())) {
        QSKIP("Window not exposed on Windows, probably running in a headless CI environment.");
    }
#else
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
#endif
    QVERIFY(m_mainWindow->isVisible());
    m_mainWindow->windowHandle()->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(m_mainWindow.data()));

    QAction *showPlacesPanelAction = m_mainWindow->actionCollection()->action(QStringLiteral("show_places_panel"));
    if (!showPlacesPanelAction->isChecked()) {
        showPlacesPanelAction->trigger();
        m_mainWindow->activeViewContainer()->view()->setFocus();
    }

    QVERIFY(viewDirectoryLoadingCompletedSpy.count() > 0 || viewDirectoryLoadingCompletedSpy.wait());
    QTRY_COMPARE(view->m_view->m_visibleItems.count(), view->m_model->count());

    view->markUrlsAsSelected({QUrl(testDir->url().toString() + "/file1")});
    view->updateViewState();
    view->renameSelectedItems();

    QVERIFY(view->m_view->m_editingRole);

    // Simulate switching to another window:
    QMainWindow otherWindow;
    otherWindow.show();
    otherWindow.windowHandle()->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(&otherWindow));

    // Switch back to Dolphin:
    m_mainWindow->windowHandle()->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(m_mainWindow.data()));

    // Focus must not have leaked to the Places panel or other panels
    QWidget *placesPanel = reinterpret_cast<QWidget *>(m_mainWindow->m_placesPanel);
    QVERIFY(!placesPanel->hasFocus());

    // Keyboard navigation must still work
    const int initialIndex = view->m_view->controller()->selectionManager()->currentItem();
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Right);
    const int newIndex = view->m_view->controller()->selectionManager()->currentItem();
    QVERIFY(newIndex != initialIndex || view->m_view->m_editingRole);
}

// Renaming an item that re-sorts to an off-screen position must scroll it back into view. BUG: 354330
void DolphinMainWindowTest::testScrollToRenamedItem()
{
    // Avoid a modal dialog blocking the test when the rename changes the guessed file type.
    GeneralSettings::setConfirmRenameFileType(false);

    QScopedPointer<TestDir> testDir{new TestDir()};
    QStringList fileNames;
    for (int i = 0; i < 100; ++i) {
        fileNames << QStringLiteral("file%1").arg(i, 3, 10, QLatin1Char('0')); // file000..file099
    }
    testDir->createFiles(fileNames);

    m_mainWindow->openDirectories({testDir->url()}, false);
    m_mainWindow->resize(500, 300); // small enough that the full listing does not fit
    m_mainWindow->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));

    DolphinView *view = m_mainWindow->activeViewContainer()->view();
    view->setViewMode(DolphinView::DetailsView); // one row per item, so index maps to scroll position

    // Wait until the listing is laid out at the top with the last item off-screen,
    // rather than sleeping for a fixed duration.
    QTRY_COMPARE(view->m_model->count(), 100);
    QTRY_VERIFY(view->m_view->lastVisibleIndex() > 0 && view->m_view->lastVisibleIndex() < 99);
    QCOMPARE(view->m_view->firstVisibleIndex(), 0);

    // Rename the first (visible) item to a name that sorts last.
    const QUrl firstUrl(testDir->url().toString() + QStringLiteral("/file000"));
    view->markUrlsAsSelected({firstUrl});
    view->updateViewState();
    const int firstIndex = view->m_model->index(firstUrl);
    QCOMPARE(firstIndex, 0);

    QSignalSpy itemsMovedSpy(view->m_model, &KFileItemModel::itemsMoved);
    view->slotRoleEditingFinished(firstIndex, "text", QVariant::fromValue(EditResult{QStringLiteral("zzz"), EditDone}));

    // The renamed item re-sorts to the end once the rename is applied.
    QVERIFY(itemsMovedSpy.wait());
    const QUrl newUrl(testDir->url().toString() + QStringLiteral("/zzz"));
    const int renamedIndex = view->m_model->index(newUrl);
    QCOMPARE(renamedIndex, view->m_model->count() - 1);

    // The fix scrolls the view so the renamed item is visible again (the scroll is animated).
    QTRY_VERIFY(renamedIndex >= view->m_view->firstVisibleIndex() && renamedIndex <= view->m_view->lastVisibleIndex());
}

// A rename that keeps the item's sort position emits no itemsMoved; this must not scroll or misbehave. BUG: 354330
void DolphinMainWindowTest::testRenameWithoutResortDoesNotScroll()
{
    GeneralSettings::setConfirmRenameFileType(false);

    QScopedPointer<TestDir> testDir{new TestDir()};
    QStringList fileNames;
    for (int i = 0; i < 100; ++i) {
        fileNames << QStringLiteral("file%1").arg(i, 3, 10, QLatin1Char('0'));
    }
    testDir->createFiles(fileNames);

    m_mainWindow->openDirectories({testDir->url()}, false);
    m_mainWindow->resize(500, 300);
    m_mainWindow->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));

    DolphinView *view = m_mainWindow->activeViewContainer()->view();
    view->setViewMode(DolphinView::DetailsView);
    QTRY_COMPARE(view->m_model->count(), 100);
    QTRY_VERIFY(view->m_view->lastVisibleIndex() > 0 && view->m_view->lastVisibleIndex() < 99);
    const int firstVisibleBefore = view->m_view->firstVisibleIndex();

    // file000 -> file000a still sorts before file001, so it keeps index 0 and triggers no resort.
    const QUrl firstUrl(testDir->url().toString() + QStringLiteral("/file000"));
    view->markUrlsAsSelected({firstUrl});
    view->updateViewState();
    const int firstIndex = view->m_model->index(firstUrl);
    QCOMPARE(firstIndex, 0);

    QSignalSpy itemsMovedSpy(view->m_model, &KFileItemModel::itemsMoved);
    view->slotRoleEditingFinished(firstIndex, "text", QVariant::fromValue(EditResult{QStringLiteral("file000a"), EditDone}));

    // No resort is scheduled, so itemsMoved never fires; the wait times out (returns false).
    QVERIFY(!itemsMovedSpy.wait(500));

    // The rename was applied, the item kept its position, and the view did not scroll.
    const QUrl newUrl(testDir->url().toString() + QStringLiteral("/file000a"));
    QCOMPARE(view->m_model->index(newUrl), 0);
    QCOMPARE(view->m_view->firstVisibleIndex(), firstVisibleBefore);
}

// A rename that filters the item out of the view must not scroll to the now-hidden item. BUG: 354330
void DolphinMainWindowTest::testRenameThatHidesItemDoesNotScroll()
{
    GeneralSettings::setConfirmRenameFileType(false);

    QScopedPointer<TestDir> testDir{new TestDir()};
    QStringList fileNames;
    for (int i = 0; i < 100; ++i) {
        fileNames << QStringLiteral("file%1").arg(i, 3, 10, QLatin1Char('0'));
    }
    testDir->createFiles(fileNames);

    m_mainWindow->openDirectories({testDir->url()}, false);
    m_mainWindow->resize(500, 300);
    m_mainWindow->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));

    DolphinView *view = m_mainWindow->activeViewContainer()->view();
    view->setViewMode(DolphinView::DetailsView);
    QTRY_COMPARE(view->m_model->count(), 100);
    QTRY_VERIFY(view->m_view->lastVisibleIndex() > 0 && view->m_view->lastVisibleIndex() < 99);
    QCOMPARE(view->m_view->firstVisibleIndex(), 0);

    // Only show items whose name contains "file" (default glob mode is unanchored); all of them match,
    // so nothing is hidden yet.
    view->setNameFilter(QStringLiteral("file"));
    QTRY_COMPARE(view->m_model->count(), 100);
    const int firstVisibleBefore = view->m_view->firstVisibleIndex();

    // Rename the first visible item to a name that no longer matches the filter, hiding it.
    const QUrl firstUrl(testDir->url().toString() + QStringLiteral("/file000"));
    view->markUrlsAsSelected({firstUrl});
    view->updateViewState();
    const int firstIndex = view->m_model->index(firstUrl);
    QCOMPARE(firstIndex, 0);

    QSignalSpy itemsRemovedSpy(view->m_model, &KFileItemModel::itemsRemoved);
    view->slotRoleEditingFinished(firstIndex, "text", QVariant::fromValue(EditResult{QStringLiteral("zzz"), EditDone}));

    // The renamed item no longer matches the filter and is removed from the view.
    QVERIFY(itemsRemovedSpy.wait());
    const QUrl newUrl(testDir->url().toString() + QStringLiteral("/zzz"));
    QCOMPARE(view->m_model->index(newUrl), -1);
    QCOMPARE(view->m_model->count(), 99);

    // The item is hidden, so there is nothing to scroll to and the view stays where it was.
    QCOMPARE(view->m_view->firstVisibleIndex(), firstVisibleBefore);
}

void DolphinMainWindowTest::testThumbnailAfterRename()
{
    // Create testdir and red square jpg for testing
    QScopedPointer<TestDir> testDir{new TestDir()};
    QImage testImage(256, 256, QImage::Format_Mono);
    testImage.setColorCount(1);
    testImage.setColor(0, qRgba(255, 0, 0, 255)); // Index #0 = Red
    for (short x = 0; x < 256; ++x) {
        for (short y = 0; y < 256; ++y) {
            testImage.setPixel(x, y, 0);
        }
    }
    testImage.save(testDir.data()->path() + "/a.jpg");

    // Open dir and show it
    m_mainWindow->openDirectories({testDir->url()}, false);
    DolphinView *view = m_mainWindow->activeViewContainer()->view();
    // Prepare signal spies
    QSignalSpy viewDirectoryLoadingCompletedSpy(view, &DolphinView::directoryLoadingCompleted);
    QSignalSpy modelDirectoryLoadingCompletedSpy(view->m_model, &KFileItemModel::directoryLoadingCompleted);
    QSignalSpy previewUpdatedSpy(view->m_view->m_modelRolesUpdater, &KFileItemModelRolesUpdater::previewJobFinished);
    // Show window and check that our preview has been updated, then wait for it to appear
    m_mainWindow->show();
    QVERIFY(viewDirectoryLoadingCompletedSpy.wait());
    QVERIFY(previewUpdatedSpy.wait());
#ifdef Q_OS_WIN
    if (!QTest::qWaitForWindowExposed(m_mainWindow.data())) {
        QSKIP("Window not exposed on Windows, probably running in a headless CI environment.");
    }
#else
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
#endif
    QVERIFY(m_mainWindow->isVisible());
    QTRY_COMPARE(view->m_view->m_visibleItems.count(), view->m_model->count()); // wait for all file widgets to be laid out

    // Set image selected and rename it to b.jpg, make sure editing role is working
    view->markUrlsAsSelected({QUrl(testDir->url().toString() + "/a.jpg")});
    view->updateViewState();
    view->renameSelectedItems();
    QVERIFY(view->m_view->m_editingRole);
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_B);
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Enter);
    // Make sure that rename worked. Whale: wait for the renamed item rather than for any change
    // of the items: the rename reaches the model only when the directory lister reports it, and
    // the roles updater changes items (icons, previews) in the meantime.
    const QUrl renamedUrl(testDir->url().toString() + "/b.jpg");
    QTRY_VERIFY(view->m_model->index(renamedUrl) >= 0);
    QVERIFY(!view->m_view->m_editingRole);

    // The renamed file must still show a thumbnail afterwards. Don't require a fresh preview
    // job to run: a rename keeps the file's content and its already-correct thumbnail, so
    // whether a new job is dispatched is timing- and platform-dependent.
    const int renamedIndex = view->m_model->index(renamedUrl);
    QTRY_VERIFY(!view->m_model->data(renamedIndex).value("iconPixmap").value<QPixmap>().isNull());
    QCOMPARE(view->m_model->fileItem(renamedIndex).name(), "b.jpg");
    QCOMPARE(view->m_model->count(), 1);
}

void DolphinMainWindowTest::testViewModeAfterDynamicView()
{
    GeneralSettings *settings = GeneralSettings::self();
    settings->setGlobalViewProps(true);
    settings->setDynamicView(true);
    settings->save();

    // prepare test data
    QScopedPointer<TestDir> testDir{new TestDir()};
    QString testDirUrl(QDir::cleanPath(testDir->url().toString()));
    testDir->createDir("a");
    QImage testImage(256, 256, QImage::Format_Mono);
    testImage.setColorCount(1);
    testImage.setColor(0, qRgba(255, 0, 0, 255)); // Index #0 = Red
    for (short x = 0; x < 256; ++x) {
        for (short y = 0; y < 256; ++y) {
            testImage.setPixel(x, y, 0);
        }
    }
    testImage.save(testDir->url().path() + "/a/1.jpg");

    // open test dir and set default view mode to "Details"
    m_mainWindow->openDirectories({testDirUrl}, false);
    DolphinView *view = m_mainWindow->activeViewContainer()->view();
    QSignalSpy viewDirectoryLoadingCompletedSpy(view, &DolphinView::directoryLoadingCompleted);
    QSignalSpy modelDirectoryLoadingCompletedSpy(view->m_model, &KFileItemModel::directoryLoadingCompleted);
    m_mainWindow->show();
    QVERIFY(viewDirectoryLoadingCompletedSpy.wait());
#ifdef Q_OS_WIN
    if (!QTest::qWaitForWindowExposed(m_mainWindow.data())) {
        QSKIP("Window not exposed on Windows, probably running in a headless CI environment.");
    }
#else
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
#endif
    QVERIFY(m_mainWindow->isVisible());
    m_mainWindow->actionCollection()->action(QStringLiteral("details"))->trigger();
    QCOMPARE(view->m_mode, DolphinView::DetailsView);

    // move to child folder and check that dynamic view changed view mode to icons
    m_mainWindow->openFiles({testDirUrl + "/a"}, false);
    view->m_model->loadDirectory(QUrl(testDirUrl + "/a"));
    view->setUrl(QUrl(testDirUrl + "/a"));
    QVERIFY(viewDirectoryLoadingCompletedSpy.wait());
    QTRY_COMPARE_WITH_TIMEOUT(view->m_mode, DolphinView::IconsView, 200);

    // go back to parent folder and check that view mode reverted to details
    m_mainWindow->actionCollection()->action(KStandardAction::name(KStandardAction::Back))->trigger();
    view->m_model->loadDirectory(testDir->url());
    view->setUrl(testDir->url());
    QVERIFY(viewDirectoryLoadingCompletedSpy.wait());
    QTRY_COMPARE_WITH_TIMEOUT(view->m_mode, DolphinView::DetailsView, 200);

    // test for local views
    settings->setGlobalViewProps(false);
    settings->save();

    // go to child folder and check DynamicViewPassed key in view properties as well as view mode
    m_mainWindow->openFiles({testDirUrl + "/a"}, false);
    view->m_model->loadDirectory(QUrl(testDirUrl + "/a"));
    view->setUrl(QUrl(testDirUrl + "/a"));
    QVERIFY(viewDirectoryLoadingCompletedSpy.wait());
    QTRY_COMPARE_WITH_TIMEOUT(view->m_mode, DolphinView::IconsView, 100);
    QTRY_VERIFY_WITH_TIMEOUT(ViewProperties(view->viewPropertiesUrl()).dynamicViewPassed(), 200);

    // change view mode of child folder to "Details"
    m_mainWindow->actionCollection()->action(QStringLiteral("details"))->trigger();
    QCOMPARE(view->m_mode, DolphinView::DetailsView);

    // go back to parent folder
    m_mainWindow->actionCollection()->action(KStandardAction::name(KStandardAction::Back))->trigger();
    view->m_model->loadDirectory(testDir->url());
    view->setUrl(testDir->url());
    QVERIFY(modelDirectoryLoadingCompletedSpy.wait());
    QCOMPARE(view->m_mode, DolphinView::DetailsView);
    QVERIFY(!ViewProperties(view->viewPropertiesUrl()).dynamicViewPassed());

    // store parent current zoom level
    const int parentZoomLevel = view->zoomLevel();

    // go to child folder and make sure view mode change to "Details" is permanent
    m_mainWindow->openFiles({testDirUrl + "/a"}, false);
    view->m_model->loadDirectory(QUrl(testDirUrl + "/a"));
    view->setUrl(QUrl(testDirUrl + "/a"));
    QVERIFY(modelDirectoryLoadingCompletedSpy.wait());
    QCOMPARE(view->m_mode, DolphinView::DetailsView);
    QVERIFY(ViewProperties(view->viewPropertiesUrl()).dynamicViewPassed());

    // still on child, change view zoom level
    const int childZoomLevel = view->zoomLevel() + 2;
    view->setZoomLevel(childZoomLevel);

    // go back to parent folder and check for zoom level
    m_mainWindow->actionCollection()->action(KStandardAction::name(KStandardAction::Back))->trigger();
    view->m_model->loadDirectory(testDir->url());
    view->setUrl(testDir->url());
    QVERIFY(modelDirectoryLoadingCompletedSpy.wait());
    QCOMPARE(view->zoomLevel(), parentZoomLevel);
    QVERIFY(!ViewProperties(view->viewPropertiesUrl()).dynamicViewPassed());

    // go to child and check if zoom level is permanent
    m_mainWindow->openFiles({testDirUrl + "/a"}, false);
    view->m_model->loadDirectory(QUrl(testDirUrl + "/a"));
    view->setUrl(QUrl(testDirUrl + "/a"));
    QVERIFY(modelDirectoryLoadingCompletedSpy.wait());
    QCOMPARE(view->zoomLevel(), childZoomLevel);
    QVERIFY(ViewProperties(view->viewPropertiesUrl()).dynamicViewPassed());

    // test for global views
    settings->setGlobalViewProps(true);
    settings->save();
    QVERIFY(GeneralSettings::globalViewProps());

    // go back to parent folder and set zoom level
    m_mainWindow->actionCollection()->action(KStandardAction::name(KStandardAction::Back))->trigger();
    view->m_model->loadDirectory(testDir->url());
    view->setUrl(testDir->url());
    QVERIFY(modelDirectoryLoadingCompletedSpy.wait());

    // zoom isn't changed
    QCOMPARE(view->zoomLevel(), childZoomLevel);

    // change the zoom
    view->setZoomLevel(parentZoomLevel + 1);
    QCOMPARE(view->zoomLevel(), parentZoomLevel + 1);
    QVERIFY(!ViewProperties(view->viewPropertiesUrl()).dynamicViewPassed());

    // go to child and check if zoom level remains the same
    m_mainWindow->openFiles({testDirUrl + "/a"}, false);
    view->m_model->loadDirectory(QUrl(testDirUrl + "/a"));
    view->setUrl(QUrl(testDirUrl + "/a"));
    QVERIFY(modelDirectoryLoadingCompletedSpy.wait());

    ViewModeSettings modeDefaultSettings{DolphinView::IconsView};
    auto defaultPreviewIconSize = modeDefaultSettings.previewSize();
    auto defaultPreviewZoom = ZoomLevelInfo::zoomLevelForIconSize(QSize(defaultPreviewIconSize, defaultPreviewIconSize));
    // dynamic view works
    QCOMPARE(view->m_mode, DolphinView::IconsView);
    QCOMPARE(view->zoomLevel(), defaultPreviewZoom);
    // that's the global settings, no dynamicViewPassed saved
    QVERIFY(!ViewProperties(view->viewPropertiesUrl()).dynamicViewPassed());
}

void DolphinMainWindowTest::testActivationAndTabTitleAfterRenameOpeningFolder()
{
    QScopedPointer<TestDir> testDir{new TestDir()};
    testDir->createDir("a");
    const QUrl parentDirUrl = QUrl::fromLocalFile(testDir->url().toLocalFile());
    const QUrl childDirUrl = QUrl::fromLocalFile(testDir->url().toLocalFile() + "/a");

    auto tabWidget = m_mainWindow->findChild<DolphinTabWidget *>("tabWidget");
    QVERIFY(tabWidget);

    // Tab 0: Open childDirUrl
    m_mainWindow->openDirectories({childDirUrl}, false);
    m_mainWindow->show();
#ifdef Q_OS_WIN
    if (!QTest::qWaitForWindowExposed(m_mainWindow.data())) {
        QSKIP("Window not exposed on Windows, probably running in a headless CI environment.");
    }
#else
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
#endif
    QVERIFY(m_mainWindow->isVisible());

    // Tab 0: Enable split view
    m_mainWindow->actionCollection()->action(QStringLiteral("split_view"))->setChecked(true);
    m_mainWindow->actionCollection()->action(QStringLiteral("split_view"))->trigger();
    QVERIFY(tabWidget->currentTabPage()->splitViewEnabled());

    // Tab 1: Open childDirUrl
    tabWidget->openNewActivatedTab(childDirUrl);

    // Tab 1: Open parentDirUrl in right view
    m_mainWindow->actionCollection()->action(QStringLiteral("split_view"))->setChecked(true);
    m_mainWindow->actionCollection()->action(QStringLiteral("split_view"))->trigger();
    QVERIFY(tabWidget->currentTabPage()->splitViewEnabled());

    DolphinView *view = m_mainWindow->activeViewContainer()->view();
    view->m_model->loadDirectory(parentDirUrl);
    view->setUrl(parentDirUrl);

    // Check current view is right view
    QVERIFY(tabWidget->currentTabPage()->secondaryViewContainer()->isActive());

    // Check all tab titles are correct
    // Tab 0: (a) | a
    // Tab 1: (a) | parentDir
    const QString parentDirName = QFileInfo(parentDirUrl.toString()).fileName();
    const QString childDirName = QFileInfo(childDirUrl.toString()).fileName();
    const QString expectedTab0Title = QStringLiteral("(%1) | %2").arg(childDirName, childDirName);
    const QString expectedTab1Title = QStringLiteral("(%1) | %2").arg(childDirName, parentDirName);
    QCOMPARE(tabWidget->tabText(0), expectedTab0Title);
    QCOMPARE(tabWidget->tabText(1), expectedTab1Title);

    // Prepare signal spies
    QSignalSpy viewDirectoryLoadingCompletedSpy(view, &DolphinView::directoryLoadingCompleted);
    QSignalSpy itemsChangedSpy(view->m_model, &KFileItemModel::itemsChanged);

    QVERIFY(viewDirectoryLoadingCompletedSpy.wait());

    // Rename child dir to "b"
    view->markUrlsAsSelected({childDirUrl});
    view->updateViewState();
    view->renameSelectedItems(); // Rename inline

    QTest::keyClick(QApplication::focusWidget(), Qt::Key_B);
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Enter);
    QVERIFY(itemsChangedSpy.wait()); // Make sure that rename worked
    QVERIFY(viewDirectoryLoadingCompletedSpy.wait()); // and the directory has finished loading

    // Check current view is right view
    QVERIFY(tabWidget->currentTabPage()->secondaryViewContainer()->isActive());

    // Check navigator in left view is inactive
    auto leftViewNavigator = tabWidget->currentTabPage()->primaryViewContainer()->urlNavigator();
    QVERIFY(!leftViewNavigator->isActive());

    // Check all tab titles are correct after rename
    // Tab 0: (b) | b
    // Tab 1: (b) | parentDir
    const QString newChildDirName = QStringLiteral("b");
    const QString expectedNewTab0Title = QStringLiteral("(%1) | %2").arg(newChildDirName, newChildDirName);
    const QString expectedNewTab1Title = QStringLiteral("(%1) | %2").arg(newChildDirName, parentDirName);
    QCOMPARE(tabWidget->tabText(0), expectedNewTab0Title);
    QCOMPARE(tabWidget->tabText(1), expectedNewTab1Title);
}

// Restoring a saved split tab brings back the split, the tab's label, and which of the two panes
// the user had active.
void DolphinMainWindowTest::testRestoreStateKeepsTheActiveSplitPane()
{
    m_mainWindow->openDirectories({QUrl::fromLocalFile(QDir::homePath())}, false);
    m_mainWindow->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));

    auto tabWidget = m_mainWindow->findChild<DolphinTabWidget *>("tabWidget");
    QVERIFY(tabWidget);

    // A split tab whose left pane is the active one. Splitting activates the right pane, so the
    // restore has to change which pane is active rather than leave it as it found it.
    m_mainWindow->actionCollection()->action(QStringLiteral("split_view"))->trigger();
    auto savedTab = tabWidget->currentTabPage();
    QVERIFY(savedTab->splitViewEnabled());
    savedTab->primaryViewContainer()->setActive(true);
    QVERIFY(savedTab->primaryViewActive());
    savedTab->setCustomLabel(QStringLiteral("restored"));
    const QByteArray state = savedTab->saveState();
    QVERIFY(!state.isEmpty());

    // Restore it onto a second, unsplit tab.
    tabWidget->openNewActivatedTab(QUrl::fromLocalFile(QDir::homePath()));
    auto restoredTab = tabWidget->currentTabPage();
    QVERIFY(restoredTab != savedTab);
    QVERIFY(!restoredTab->splitViewEnabled());

    restoredTab->restoreState(state);

    QVERIFY(restoredTab->splitViewEnabled());
    QCOMPARE(restoredTab->customLabel(), QStringLiteral("restored"));
    QVERIFY(restoredTab->primaryViewActive());
    QCOMPARE(restoredTab->activeViewContainer(), restoredTab->primaryViewContainer());
    QVERIFY(restoredTab->primaryViewContainer()->isActive());
    QVERIFY(!restoredTab->secondaryViewContainer()->isActive());

    tabWidget->closeTab(1);
}

// slotViewActivated() must follow the view that emitted activated(). It used to toggle
// m_primaryViewActive instead, so once that flag and a view's own active state disagreed, the
// next activation set the other pane active and shortcuts went to the wrong one.
void DolphinMainWindowTest::testActiveViewFollowsTheActivatedView()
{
    m_mainWindow->openDirectories({QUrl::fromLocalFile(QDir::homePath())}, false);
    m_mainWindow->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));

    auto tabWidget = m_mainWindow->findChild<DolphinTabWidget *>("tabWidget");
    QVERIFY(tabWidget);
    m_mainWindow->actionCollection()->action(QStringLiteral("split_view"))->trigger();
    auto tabPage = tabWidget->currentTabPage();
    QVERIFY(tabPage->splitViewEnabled());

    // Make the left pane the active one, as a click in it would.
    tabPage->primaryViewContainer()->setActive(true);
    QVERIFY(tabPage->primaryViewActive());

    // Make the two disagree: the view is no longer active, but m_primaryViewActive still names it.
    tabPage->primaryViewContainer()->view()->setActive(false);
    QVERIFY(tabPage->primaryViewActive());

    // Activating the left pane again must leave it active, not switch to the right one.
    tabPage->primaryViewContainer()->view()->setActive(true);
    QVERIFY(tabPage->primaryViewActive());
    QCOMPARE(tabPage->activeViewContainer(), tabPage->primaryViewContainer());
    QCOMPARE(m_mainWindow->activeViewContainer(), tabPage->primaryViewContainer());
}

// The shortcuts and toolbar configuration dialogs list an action under its text(), so the split
// view action keeps its name there and adds the current state after it. The toolbar button shows
// iconText(), which is the state on its own.
void DolphinMainWindowTest::testSplitActionKeepsItsNameWhenSplit()
{
    m_mainWindow->openDirectories({QUrl::fromLocalFile(QDir::homePath())}, false);
    m_mainWindow->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));

    auto tabWidget = m_mainWindow->findChild<DolphinTabWidget *>("tabWidget");
    QVERIFY(tabWidget);
    QVERIFY(!tabWidget->currentTabPage()->splitViewEnabled());

    QAction *splitAction = m_mainWindow->actionCollection()->action(QStringLiteral("split_view"));
    QVERIFY(splitAction);
    const QString name = splitAction->text();
    QVERIFY(!name.isEmpty());
    const QString unsplitLabel = splitAction->iconText();

    splitAction->trigger();
    QVERIFY(tabWidget->currentTabPage()->splitViewEnabled());

    QVERIFY(splitAction->text().startsWith(name));
    QVERIFY(splitAction->text() != name);
    QVERIFY(splitAction->iconText() != unsplitLabel);
    QVERIFY(!splitAction->iconText().startsWith(name));

    splitAction->trigger();
    QVERIFY(!tabWidget->currentTabPage()->splitViewEnabled());

    QCOMPARE(splitAction->text(), name);
    QCOMPARE(splitAction->iconText(), unsplitLabel);
}

// Test that switching tabs does not spuriously toggle which split-view pane is active.
// Regression test for the bug where DolphinTabPage::setActive(true) during tab switch
// caused DolphinView::activated() to reach slotViewActivated(), which toggled
// m_primaryViewActive and connected MainWindow signals to the wrong view container.
void DolphinMainWindowTest::testActiveViewAfterTabSwitchWithSplitView()
{
    m_mainWindow->openDirectories({QUrl::fromLocalFile(QDir::homePath())}, false);
    m_mainWindow->show();
#ifdef Q_OS_WIN
    if (!QTest::qWaitForWindowExposed(m_mainWindow.data())) {
        QSKIP("Window not exposed on Windows, probably running in a headless CI environment.");
    }
#else
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
#endif
    QVERIFY(m_mainWindow->isVisible());

    auto tabWidget = m_mainWindow->findChild<DolphinTabWidget *>("tabWidget");
    QVERIFY(tabWidget);

    // Enable split view on the first tab. After this, the secondary (right) pane
    // becomes active via slotViewActivated(), so primaryViewActive() is false.
    m_mainWindow->actionCollection()->action(QStringLiteral("split_view"))->trigger();
    QVERIFY(tabWidget->currentTabPage()->splitViewEnabled());
    QVERIFY(!tabWidget->currentTabPage()->primaryViewActive());
    auto firstTabPage = tabWidget->currentTabPage();
    auto firstTabSecondary = firstTabPage->secondaryViewContainer();
    QVERIFY(firstTabSecondary->isActive());

    // Open a second tab and switch to it.
    tabWidget->openNewActivatedTab(QUrl::fromLocalFile(QDir::homePath()));
    QCOMPARE(tabWidget->count(), 2);
    QCOMPARE(tabWidget->currentIndex(), 1);

    // Spy on activeViewChanged to count emissions during the tab switch back.
    QSignalSpy activeViewChangedSpy(tabWidget, &DolphinTabWidget::activeViewChanged);

    // Switch back to the first tab.
    tabWidget->setCurrentIndex(0);
    QCOMPARE(tabWidget->currentTabPage(), firstTabPage);

    // activeViewChanged must be emitted exactly once — by currentTabChanged itself.
    // A spurious second emission would indicate slotViewActivated() fired during
    // the programmatic setActive(true) and toggled m_primaryViewActive.
    QCOMPARE(activeViewChangedSpy.count(), 1);

    // The secondary pane must still be the designated active one.
    QVERIFY(!firstTabPage->primaryViewActive());
    QCOMPARE(firstTabPage->activeViewContainer(), firstTabSecondary);
    QVERIFY(firstTabSecondary->isActive());
    QVERIFY(!firstTabPage->primaryViewContainer()->isActive());
}

/**
 * A KFileItemAction plugin may spin the event loop while the context menu queries it, so the
 * KFileItemActions instance the menu was built from must survive unchanged until the menu is
 * gone. Recreating it in between left the plugins queried afterwards with an empty item list.
 * See BUG: 519624
 */
void DolphinMainWindowTest::testFileItemActionsOutliveContextMenu()
{
    QScopedPointer<TestDir> testDir{new TestDir()};
    testDir->createFile("a-file");

    m_mainWindow->openDirectories({QDir::cleanPath(testDir->url().toString())}, false);
    m_mainWindow->show();
#ifdef Q_OS_WIN
    if (!QTest::qWaitForWindowExposed(m_mainWindow.data())) {
        QSKIP("Window not exposed on Windows, probably running in a headless CI environment.");
    }
#else
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
#endif

    DolphinView *view = m_mainWindow->m_activeViewContainer->view();
    QTRY_COMPARE(view->items().count(), 1);

    const QPointer<KFileItemActions> fileItemActions = m_mainWindow->m_fileItemActions;
    QVERIFY(fileItemActions);

    bool ranReentrantSetup = false;
    bool keptSameInstance = false;
    bool deferredSetup = false;
    bool menuWasShown = false;
    int attempts = 0;

    // Runs while the menu below owns the KFileItemActions instance, like a plugin spinning
    // the event loop would. The menu is only up once exec() is reached, so keep trying.
    QTimer reentrancyTimer;
    reentrancyTimer.setInterval(10);
    connect(&reentrancyTimer, &QTimer::timeout, m_mainWindow.data(), [&]() {
        if (!ranReentrantSetup) {
            m_mainWindow->setupFileItemActions();
            keptSameInstance = m_mainWindow->m_fileItemActions == fileItemActions;
            deferredSetup = m_mainWindow->m_fileItemActionsSetupPending;
            ranReentrantSetup = true;
        }

        DolphinContextMenu *contextMenu = m_mainWindow->findChild<DolphinContextMenu *>();
        if (!contextMenu) {
            return;
        }

        menuWasShown = contextMenu->isVisible();
        // Fail the test instead of blocking the run if the platform never maps the popup.
        if (!menuWasShown && ++attempts <= 200) {
            return;
        }

        contextMenu->close();
        reentrancyTimer.stop();
    });
    reentrancyTimer.start();

    m_mainWindow->openContextMenu(m_mainWindow->mapToGlobal(m_mainWindow->rect().center()), KFileItem(), KFileItemList(), view->url());

    QVERIFY(menuWasShown);
    QVERIFY(keptSameInstance);
    QVERIFY(deferredSetup);

    QVERIFY(!m_mainWindow->m_contextMenuOpen);
    QVERIFY(!m_mainWindow->m_fileItemActionsSetupPending);
    QTRY_VERIFY(fileItemActions.isNull());
}

void DolphinMainWindowTest::testAiCanvas()
{
#if HAVE_AI_CANVAS
    // The AI canvas (CV1): a panel of its own, filled by the agent's canvas tools.
    QScopedPointer<TestDir> testDir{new TestDir()};
    testDir->createDir(QStringLiteral("pictures"));
    const QString picture = testDir->url().toLocalFile() + QStringLiteral("/pictures/red.png");
    QImage image(16, 16, QImage::Format_RGB32);
    image.fill(Qt::red);
    QVERIFY(image.save(picture));
    m_mainWindow->openDirectories({testDir->url()}, false);
    m_mainWindow->showNormal();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));

    auto *dock = m_mainWindow->findChild<QDockWidget *>(QStringLiteral("aiCanvasDock"));
    QVERIFY(dock);
    auto *canvas = qobject_cast<WhaleAiCanvasPanel *>(dock->widget());
    QVERIFY(canvas);
    QVERIFY2(canvas->qmlErrors().isEmpty(), qPrintable(canvas->qmlErrors().join(QLatin1Char('\n'))));
    QAction *toggle = m_mainWindow->actionCollection()->action(QStringLiteral("show_ai_canvas_panel"));
    QVERIFY(toggle);
    toggle->setChecked(false);
    QTRY_VERIFY(dock->isHidden());

    // Showing something brings the hidden canvas into view.
    auto *panel = m_mainWindow->findChild<WhaleAiPanel *>();
    QHash<QString, WhaleAiWindowTool> tools;
    for (const WhaleAiWindowTool &tool : panel->viewActions().windowTools) {
        tools.insert(tool.name, tool);
    }
    QVERIFY(tools.contains(QStringLiteral("canvas_show")) && tools.contains(QStringLiteral("canvas_clear")) && tools.contains(QStringLiteral("get_canvas")));
    bool error = false;
    QString notice;
    tools.value(QStringLiteral("canvas_show"))
        .call({{QStringLiteral("blocks"), QJsonArray{QJsonObject{{QStringLiteral("type"), QStringLiteral("image")}, {QStringLiteral("path"), picture}}}}},
              &error,
              &notice);
    QVERIFY(!error);
    QTRY_VERIFY(dock->isVisible());
    QCOMPARE(canvas->model()->rowCount(), 1);

    // A click on a file shows it in the view.
    canvas->activate(QUrl::fromLocalFile(picture).toString());
    DolphinView *view = m_mainWindow->activeViewContainer()->view();
    QTRY_COMPARE(m_mainWindow->activeViewContainer()->url().adjusted(QUrl::StripTrailingSlash),
                 QUrl::fromLocalFile(testDir->url().toLocalFile() + QStringLiteral("/pictures")));
    QTRY_COMPARE(view->selectedItems().count(), 1);
    QCOMPARE(view->selectedItems().constFirst().url(), QUrl::fromLocalFile(picture));

    // Another file of the folder shown is selected at once (orcinus.reveal() of canvas tools did
    // nothing there: the marks wait for the next loading), also with characters a URL encodes.
    const QString other = testDir->url().toLocalFile() + QStringLiteral("/pictures/blue #1.png");
    image.fill(Qt::blue);
    QVERIFY(image.save(other));
    QTRY_COMPARE(view->items().count(), 2);
    QSignalSpy selectionChanged(m_mainWindow.data(), &DolphinMainWindow::selectionChanged);
    canvas->activate(QUrl::fromLocalFile(other).toString());
    QTRY_COMPARE(view->selectedItems().count(), 1);
    QCOMPARE(view->selectedItems().constFirst().url(), QUrl::fromLocalFile(other));
    // DolphinView reports selection changes after a short delay.
    QTRY_VERIFY(selectionChanged.count() >= 1);
    // Again the same: nothing changes, so a tool that follows the selection does not loop.
    selectionChanged.clear();
    canvas->activate(QUrl::fromLocalFile(other).toString());
    QVERIFY(!selectionChanged.wait(500));

    // A file further down is scrolled to (selecting alone did not scroll).
    for (int i = 0; i < 150; ++i) {
        testDir->createFile(QStringLiteral("pictures/zz-%1.txt").arg(i, 3, 10, QLatin1Char('0')));
    }
    QTRY_COMPARE(view->items().count(), 152);
    auto *scrollBar = view->findChild<KItemListContainer *>()->verticalScrollBar();
    QCOMPARE(scrollBar->value(), 0);
    const QUrl last = QUrl::fromLocalFile(testDir->url().toLocalFile() + QStringLiteral("/pictures/zz-149.txt"));
    canvas->activate(last.toString());
    QTRY_COMPARE(view->selectedItems().count(), 1);
    QCOMPARE(view->selectedItems().constFirst().url(), last);
    QTRY_VERIFY(scrollBar->value() > 0);

    // In split view the active view shows it; the other one stays.
    m_mainWindow->actionCollection()->action(QStringLiteral("split_view"))->trigger();
    DolphinTabPage *tabPage = m_mainWindow->m_tabWidget->currentTabPage();
    QTRY_VERIFY(tabPage->splitViewEnabled());
    DolphinViewContainer *right = tabPage->secondaryViewContainer();
    QVERIFY(right);
    right->setActive(true);
    QTRY_COMPARE(m_mainWindow->activeViewContainer(), right);
    right->setUrl(testDir->url());
    QTRY_VERIFY(!right->view()->items().isEmpty());
    const QUrl leftUrl = tabPage->primaryViewContainer()->url();
    canvas->activate(QUrl::fromLocalFile(picture).toString());
    QTRY_COMPARE(right->url().adjusted(QUrl::StripTrailingSlash), QUrl::fromLocalFile(testDir->url().toLocalFile() + QStringLiteral("/pictures")));
    QTRY_COMPARE(right->view()->selectedItems().count(), 1);
    QCOMPARE(right->view()->selectedItems().constFirst().url(), QUrl::fromLocalFile(picture));
    QCOMPARE(tabPage->primaryViewContainer()->url(), leftUrl);
    m_mainWindow->actionCollection()->action(QStringLiteral("split_view"))->trigger();
    QTRY_VERIFY(!tabPage->splitViewEnabled());
    view = m_mainWindow->activeViewContainer()->view();

    // A new conversation clears it.
    Q_EMIT panel->conversationCleared();
    QCOMPARE(canvas->model()->rowCount(), 0);

    // The shipped profile "AI Workbench": the canvas and the chat, no other panel.
    const QList<WhaleStyle> shipped = WhaleDefaultStyles::styles();
    const auto workbench = std::find_if(shipped.cbegin(), shipped.cend(), [](const WhaleStyle &style) {
        return style.id == QLatin1String("ai-workbench");
    });
    QVERIFY(workbench != shipped.cend());
    dock->hide();
    WhaleStyleManager::ensure(m_mainWindow.data())->applyStyle(*workbench);
    QTRY_VERIFY(dock->isVisible());
    QVERIFY(m_mainWindow->findChild<QDockWidget *>(QStringLiteral("aiDock"))->isVisible());
    QVERIFY(m_mainWindow->findChild<QDockWidget *>(QStringLiteral("placesDock"))->isHidden());
    QCOMPARE(m_mainWindow->dockWidgetArea(dock), Qt::LeftDockWidgetArea);
    QCOMPARE(m_mainWindow->dockWidgetArea(m_mainWindow->findChild<QDockWidget *>(QStringLiteral("aiDock"))), Qt::RightDockWidgetArea);
    dock->hide();
    m_mainWindow->findChild<QDockWidget *>(QStringLiteral("aiDock"))->hide();
    m_mainWindow->findChild<QDockWidget *>(QStringLiteral("placesDock"))->show();
#else
    QSKIP("Built without the AI canvas");
#endif
}

/**
 * In the columns view a place from the Places panel is the first column, as on a new start, and
 * not a column below the folder that was open.
 */
void DolphinMainWindowTest::testAPlaceOpensAsTheFirstColumn()
{
    QScopedPointer<TestDir> testDir{new TestDir()};
    testDir->createDir("a/b");
    const QUrl b = QUrl::fromLocalFile(testDir->path() + QStringLiteral("/a/b"));

    m_mainWindow->openDirectories({testDir->url()}, false);
    m_mainWindow->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
    DolphinViewContainer *container = m_mainWindow->activeViewContainer();
    container->setViewMode(DolphinView::ColumnsView);
    auto *columns = qobject_cast<DolphinColumnsView *>(container->view());
    QVERIFY(columns);

    m_mainWindow->changeUrl(b);
    QTRY_COMPARE(columns->url(), b);
    QVERIFY(columns->columnCount() > 1);

    m_mainWindow->changeUrl(testDir->url());
    QTRY_COMPARE(columns->url(), testDir->url());
    m_mainWindow->slotPlaceActivated(b);
    QCOMPARE(columns->url(), b);
    QCOMPARE(columns->columnCount(), 1);
    QCOMPARE(columns->columnAt(0)->dirUrl(), b);
}

/**
 * In the columns view a folder opened from outside the view is the first column, also below a place.
 */
void DolphinMainWindowTest::testAFolderOpenedFromOutsideIsTheFirstColumn()
{
    QScopedPointer<TestDir> testDir{new TestDir(QDir::homePath() + QStringLiteral("/columns-XXXXXX"))};
    testDir->createDir("a/b");
    const QUrl b = QUrl::fromLocalFile(testDir->path() + QStringLiteral("/a/b"));
    auto *places = DolphinPlacesModelSingleton::instance().placesModel();
    const QUrl a = QUrl::fromLocalFile(testDir->path() + QStringLiteral("/a"));
    places->addPlace(QStringLiteral("a"), a);
    auto removePlace = qScopeGuard([places, a]() {
        places->removePlace(places->closestItem(a));
    });

    m_mainWindow->openDirectories({b}, false);
    m_mainWindow->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
    DolphinViewContainer *container = m_mainWindow->activeViewContainer();
    container->setViewMode(DolphinView::ColumnsView);
    auto *columns = qobject_cast<DolphinColumnsView *>(container->view());
    QVERIFY(columns);

    QTRY_COMPARE(columns->url(), b);
    QCOMPARE(columns->columnCount(), 1);
    QCOMPARE(columns->columnAt(0)->dirUrl(), b);
}

/**
 * In the columns view Up from the first column adds the parent as the first column, with the folder
 * it came from selected, and the columns that were open stay.
 */
void DolphinMainWindowTest::testUpAddsTheParentAsTheFirstColumn()
{
    QScopedPointer<TestDir> testDir{new TestDir()};
    testDir->createDir("a/b");
    const QUrl a = QUrl::fromLocalFile(testDir->path() + QStringLiteral("/a"));
    const QUrl b = QUrl::fromLocalFile(testDir->path() + QStringLiteral("/a/b"));

    m_mainWindow->openDirectories({b}, false);
    m_mainWindow->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
    DolphinViewContainer *container = m_mainWindow->activeViewContainer();
    container->setViewMode(DolphinView::ColumnsView);
    auto *columns = qobject_cast<DolphinColumnsView *>(container->view());
    QVERIFY(columns);
    QTRY_COMPARE(columns->url(), b);
    QCOMPARE(columns->columnCount(), 1);

    QAction *up = m_mainWindow->actionCollection()->action(KStandardAction::name(KStandardAction::Up));
    up->trigger();
    QTRY_COMPARE(columns->url().adjusted(QUrl::StripTrailingSlash), a);
    QCOMPARE(columns->columnCount(), 2);
    QCOMPARE(columns->columnAt(0)->dirUrl().adjusted(QUrl::StripTrailingSlash), a);
    QCOMPARE(columns->columnAt(1)->dirUrl(), b);
    QCOMPARE(columns->activeColumnIndex(), 0);
    DolphinColumnPane *aColumn = columns->columnAt(0);
    QTRY_VERIFY(aColumn->model()->index(b) >= 0);
    QVERIFY(aColumn->controller()->selectionManager()->isSelected(aColumn->model()->index(b)));
    // Listing the new column does not move the url to the last column.
    QTest::qWait(300); // UNAVOIDABLE: checks that the url does not move to the last column
    QCOMPARE(columns->url().adjusted(QUrl::StripTrailingSlash), a);

    up->trigger();
    QTRY_COMPARE(columns->url().adjusted(QUrl::StripTrailingSlash), testDir->url().adjusted(QUrl::StripTrailingSlash));
    QCOMPARE(columns->columnCount(), 3);
    QCOMPARE(columns->columnAt(1)->dirUrl().adjusted(QUrl::StripTrailingSlash), a);
    QCOMPARE(columns->columnAt(2)->dirUrl(), b);
    QCOMPARE(columns->activeColumnIndex(), 0);
}

void DolphinMainWindowTest::testARestoredTabReopensItsColumns()
{
    // A restored session shows the columns that were open, as it shows the expanded folders of
    // the details view.
    QScopedPointer<TestDir> testDir{new TestDir()};
    testDir->createDir("a/b/c");
    const QUrl a = QUrl::fromLocalFile(testDir->path() + QStringLiteral("/a"));
    const QUrl b = QUrl::fromLocalFile(testDir->path() + QStringLiteral("/a/b"));
    const QUrl c = QUrl::fromLocalFile(testDir->path() + QStringLiteral("/a/b/c"));

    m_mainWindow->openDirectories({a}, false);
    m_mainWindow->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
    DolphinViewContainer *container = m_mainWindow->activeViewContainer();
    container->setViewMode(DolphinView::ColumnsView);
    auto *columns = qobject_cast<DolphinColumnsView *>(container->view());
    QVERIFY(columns);
    container->setUrl(b);
    QTRY_COMPARE(columns->url(), b);
    container->setUrl(c);
    QTRY_COMPARE(columns->url(), c);
    QCOMPARE(columns->columnCount(), 3);

    auto tabWidget = m_mainWindow->findChild<DolphinTabWidget *>("tabWidget");
    QVERIFY(tabWidget);
    QTemporaryDir configDir;
    QVERIFY(configDir.isValid());
    KConfig config(configDir.filePath(QStringLiteral("sessionrc")), KConfig::SimpleConfig);
    KConfigGroup group = config.group(QStringLiteral("Session"));
    tabWidget->saveProperties(group);

    tabWidget->openNewActivatedTab(QUrl::fromLocalFile(QDir::homePath()));
    tabWidget->closeTab(0);
    QCOMPARE(tabWidget->count(), 1);
    tabWidget->readProperties(group);

    DolphinViewContainer *restored = tabWidget->tabPageAt(0)->primaryViewContainer();
    QTRY_COMPARE(restored->url(), c);
    auto *restoredColumns = qobject_cast<DolphinColumnsView *>(restored->view());
    QVERIFY(restoredColumns);
    QCOMPARE(restoredColumns->columnCount(), 3);
    QCOMPARE(restoredColumns->columnAt(0)->dirUrl().adjusted(QUrl::StripTrailingSlash), a);
    QCOMPARE(restoredColumns->columnAt(1)->dirUrl(), b);
    QCOMPARE(restoredColumns->columnAt(2)->dirUrl(), c);
}

void DolphinMainWindowTest::testARestoredTabReopensItsColumnsWithAModePerFolder()
{
    // With a mode per folder, only the folder that was switched to the columns mode stores it. The
    // folders opened as columns store nothing, and the restored tab still shows the columns.
    GeneralSettings *settings = GeneralSettings::self();
    const bool globalViewProps = settings->globalViewProps();
    // A folder with no mode of its own takes the global one, which an earlier test may have left
    // in the columns mode.
    settings->setGlobalViewProps(true);
    {
        ViewProperties props(QUrl::fromLocalFile(QDir::homePath()));
        props.setViewMode(DolphinView::IconsView);
        props.save();
    }
    settings->setGlobalViewProps(false);
    settings->save();
    const auto restoreSetting = qScopeGuard([settings, globalViewProps] {
        settings->setGlobalViewProps(globalViewProps);
        settings->save();
    });

    QScopedPointer<TestDir> testDir{new TestDir()};
    testDir->createDir("a/b/c");
    const QUrl a = QUrl::fromLocalFile(testDir->path() + QStringLiteral("/a"));
    const QUrl b = QUrl::fromLocalFile(testDir->path() + QStringLiteral("/a/b"));
    const QUrl c = QUrl::fromLocalFile(testDir->path() + QStringLiteral("/a/b/c"));

    m_mainWindow->openDirectories({a}, false);
    m_mainWindow->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
    DolphinViewContainer *container = m_mainWindow->activeViewContainer();
    container->setViewMode(DolphinView::ColumnsView);
    auto *columns = qobject_cast<DolphinColumnsView *>(container->view());
    QVERIFY(columns);
    // As a click on a folder opens it.
    columns->openChild(0, b);
    QTRY_COMPARE(columns->url(), b);
    columns->openChild(1, c);
    QTRY_COMPARE(columns->url(), c);
    QCOMPARE(columns->columnCount(), 3);
    QVERIFY(ViewProperties(c).viewMode() != DolphinView::ColumnsView);

    auto tabWidget = m_mainWindow->findChild<DolphinTabWidget *>("tabWidget");
    QVERIFY(tabWidget);
    QTemporaryDir configDir;
    QVERIFY(configDir.isValid());
    KConfig config(configDir.filePath(QStringLiteral("sessionrc")), KConfig::SimpleConfig);
    KConfigGroup group = config.group(QStringLiteral("Session"));
    tabWidget->saveProperties(group);

    tabWidget->openNewActivatedTab(QUrl::fromLocalFile(QDir::homePath()));
    tabWidget->closeTab(0);
    QCOMPARE(tabWidget->count(), 1);
    tabWidget->readProperties(group);

    DolphinViewContainer *restored = tabWidget->tabPageAt(0)->primaryViewContainer();
    QTRY_COMPARE(restored->url(), c);
    auto *restoredColumns = qobject_cast<DolphinColumnsView *>(restored->view());
    QVERIFY(restoredColumns);
    QTRY_COMPARE(restoredColumns->columnCount(), 3);
    QCOMPARE(restoredColumns->columnAt(0)->dirUrl().adjusted(QUrl::StripTrailingSlash), a);
    QCOMPARE(restoredColumns->columnAt(2)->dirUrl(), c);
    // Restoring stores no mode for the folder.
    QVERIFY(ViewProperties(c).viewMode() != DolphinView::ColumnsView);
}

void DolphinMainWindowTest::testTheSelectionModeBarFollowsAViewOfAnotherMode()
{
    // In selection mode, the bottom bar offers the actions for what is selected. It keeps doing
    // so after a switch to and from the columns view, which replaces the view.
    QScopedPointer<TestDir> testDir{new TestDir()};
    testDir->createFile("a.txt");
    testDir->createFile("b.txt");
    m_mainWindow->openDirectories({testDir->url()}, false);
    m_mainWindow->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
    DolphinViewContainer *container = m_mainWindow->activeViewContainer();
    QTRY_COMPARE_WITH_TIMEOUT(container->view()->itemsCount(), 2, 5000);

    m_mainWindow->slotSetSelectionMode(true, SelectionMode::BottomBar::GeneralContents);
    auto *bottomBar = container->findChild<SelectionMode::BottomBar *>();
    QVERIFY(bottomBar);

    for (const DolphinView::Mode mode : {DolphinView::ColumnsView, DolphinView::IconsView}) {
        container->view()->clearSelection();
        QTRY_VERIFY_WITH_TIMEOUT(!bottomBar->isVisible(), 5000);

        container->setViewMode(mode);
        QTRY_COMPARE_WITH_TIMEOUT(container->view()->itemsCount(), 2, 5000);
        QVERIFY(container->view()->selectionMode());

        m_mainWindow->actionCollection()->action(KStandardAction::name(KStandardAction::SelectAll))->trigger();
        QTRY_COMPARE_WITH_TIMEOUT(container->view()->selectedItemsCount(), 2, 5000);
        QTRY_VERIFY2_WITH_TIMEOUT(bottomBar->isVisible(), qPrintable(QString::number(mode)), 5000);
    }
}

void DolphinMainWindowTest::testTheSecondViewOfASplitReportsARedirectionAsTheFirst()
{
    // The tab follows the url of the active view. A redirection in the second view of a split
    // reaches it as often as one in the first view.
    QScopedPointer<TestDir> testDir{new TestDir()};
    testDir->createDir("first");
    testDir->createFile("first/a.txt");
    testDir->createDir("second");
    testDir->createFile("second/a.txt");
    // Whale: older KIO versions (e.g. 6.24) report that file://localhost/... does not exist.
    {
        QUrl redirected = QUrl::fromLocalFile(testDir->path() + QStringLiteral("/first"));
        redirected.setHost(QStringLiteral("localhost"));
        KIO::StatJob *stat = KIO::stat(redirected, KIO::HideProgressInfo);
        if (!stat->exec()) {
            QSKIP("The file worker of this KIO does not redirect file://localhost/.");
        }
    }
    m_mainWindow->openDirectories({testDir->url()}, false);
    m_mainWindow->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
    m_mainWindow->actionCollection()->action(QStringLiteral("split_view"))->trigger();
    DolphinTabPage *page = m_mainWindow->m_tabWidget->currentTabPage();
    QVERIFY(page->splitViewEnabled());

    // The number of times that the tab reports the target of a redirection in @p container.
    const auto reportsOfARedirection = [&](DolphinViewContainer *container, const QString &folder) {
        container->setActive(true);
        const QUrl targetUrl = QUrl::fromLocalFile(testDir->path() + QLatin1Char('/') + folder);
        QUrl redirectedUrl = targetUrl;
        redirectedUrl.setHost(QStringLiteral("localhost"));
        QSignalSpy urlSpy(page, &DolphinTabPage::activeViewUrlChanged);
        container->setUrl(redirectedUrl);
        if (!QTest::qWaitFor(
                [&]() {
                    return container->view()->url().adjusted(QUrl::StripTrailingSlash) == targetUrl;
                },
                5000)) {
            return -1;
        }
        QTest::qWait(200); // UNAVOIDABLE: a second report would come from the same event, after the first
        int reports = 0;
        for (const QList<QVariant> &arguments : std::as_const(urlSpy)) {
            if (arguments.first().toUrl().adjusted(QUrl::StripTrailingSlash) == targetUrl) {
                ++reports;
            }
        }
        return reports;
    };

    const int reportsInTheFirstView = reportsOfARedirection(page->primaryViewContainer(), QStringLiteral("first"));
    QVERIFY(reportsInTheFirstView > 0);
    QCOMPARE(reportsOfARedirection(page->secondaryViewContainer(), QStringLiteral("second")), reportsInTheFirstView);
}

/**
 * The Empty Trash, Add Network Folder and Open KDE Connect buttons are taller than the url
 * navigator with a font larger than the default one. Showing one of them must not change the
 * height of the location bar row. See bugs 522650 and 527300.
 */
void DolphinMainWindowTest::testNavigatorButtonsKeepTheRowHeight()
{
    m_mainWindow->openDirectories({QUrl::fromLocalFile(QDir::homePath())}, false);
    m_mainWindow->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));

    auto navigators = static_cast<DolphinNavigatorsWidgetAction *>(m_mainWindow->actionCollection()->action(QStringLiteral("url_navigators")));
    if (!navigators) {
        // Whale: the location bars live in the file view toolbars (WhaleLocationBar, whose
        // buttons ignore their vertical size hint as well, see newButton() there).
        QSKIP("Orcinus has no url_navigators action.");
    }
    QWidget *navigatorWidget = navigators->primaryUrlNavigator()->parentWidget();
    QFont font = navigatorWidget->font();
    font.setPointSizeF(font.pointSizeF() * 1.5);
    navigatorWidget->setFont(font);

    const QList<QPushButton *> buttons = navigatorWidget->findChildren<QPushButton *>(Qt::FindDirectChildrenOnly);
    QCOMPARE(buttons.count(), 3);
    for (QPushButton *button : buttons) {
        button->hide();
    }
    const int rowHeight = navigatorWidget->sizeHint().height();

    for (QPushButton *button : buttons) {
        QVERIFY2(button->sizeHint().height() > rowHeight, qPrintable(button->text()));
        button->show();
        QCOMPARE(navigatorWidget->sizeHint().height(), rowHeight);
        button->hide();
    }
}

void DolphinMainWindowTest::cleanupTestCase()
{
    m_mainWindow->showNormal();
    m_mainWindow->actionCollection()->action(QStringLiteral("split_view"))->setChecked(false); // disable split view (starts animation)

#if HAVE_BALOO
    m_mainWindow->actionCollection()->action(QStringLiteral("show_information_panel"))->setChecked(false); // hide panel
#endif

#if HAVE_TERMINAL
    m_mainWindow->actionCollection()->action(QStringLiteral("show_terminal_panel"))->setChecked(false); // hide panel
#endif

    // Quit Dolphin to save the hiding of panels and make sure that normal Quit doesn't crash.
    m_mainWindow->actionCollection()->action(KStandardAction::name(KStandardAction::Quit))->trigger();

    // The status bar settings go back to what they were before initTestCase().
    GeneralSettings *settings = GeneralSettings::self();
    settings->setShowStatusBar(m_previousShowStatusBar);
    settings->setShowZoomSlider(m_previousShowZoomSlider);
    settings->save();
}

int main(int argc, char *argv[])
{
    TestEnvironment::isolate();

    QApplication app(argc, argv);
    app.setAttribute(Qt::AA_Use96Dpi, true);
    QTEST_SET_MAIN_SOURCE_PATH
    DolphinMainWindowTest tc;
    return QTest::qExec(&tc, argc, argv);
}

#include "dolphinmainwindowtest.moc"
void DolphinMainWindowTest::testAiAgentCommands()
{
    // The commands the window offers the agent's back channel (AI9b).
    QScopedPointer<TestDir> testDir{new TestDir()};
    testDir->createDir("a");
    m_mainWindow->openDirectories({testDir->url()}, false);
    m_mainWindow->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
    auto *panel = m_mainWindow->findChild<WhaleAiPanel *>();
    QVERIFY(panel);
    const WhaleAiViewActions &actions = panel->viewActions();
    QVERIFY(actions.actions && actions.trigger && actions.activatePane && actions.activePane);

    const QList<WhaleAiUiAction> all = actions.actions();
    QHash<QString, WhaleAiUiAction> byName;
    for (const WhaleAiUiAction &action : all) {
        QVERIFY(!action.name.isEmpty());
        QVERIFY2(!action.text.contains(QLatin1Char('&')), qPrintable(action.text));
        byName.insert(action.name, action);
    }
    // Pure submenus are left out; their entries come with their menu path.
    QVERIFY(!byName.contains(QStringLiteral("view_mode")));
    QVERIFY(!byName.contains(QStringLiteral("sort")));
    QVERIFY(!byName.contains(QStringLiteral("split_view")));
    QVERIFY(byName.contains(QStringLiteral("split_view_menu")));
    // Names are unique, so trigger_action knows what it triggers.
    QCOMPARE(byName.size(), all.size());
    QVERIFY(byName.contains(QStringLiteral("details")));
    QVERIFY(byName.value(QStringLiteral("details")).exclusive);
    QCOMPARE(byName.value(QStringLiteral("details")).menu, QStringLiteral("View"));
    QVERIFY2(byName.value(QStringLiteral("sort_by_size")).menu.contains(QStringLiteral("Sort By")),
             qPrintable(byName.value(QStringLiteral("sort_by_size")).menu));
    // Created after the menus: the panel toggles are there too.
    QVERIFY(byName.contains(QStringLiteral("show_places_panel")));
    QVERIFY(byName.contains(QStringLiteral("show_ai_panel")));

    // Triggering acts as the menu does.
    const WhaleAiUiAction hidden = byName.value(QStringLiteral("show_hidden_files"));
    QVERIFY(hidden.checkable);
    actions.trigger(QStringLiteral("show_hidden_files"));
    QCOMPARE(m_mainWindow->activeViewContainer()->view()->hiddenFilesShown(), !hidden.checked);
    actions.trigger(QStringLiteral("show_hidden_files"));
    QCOMPARE(m_mainWindow->activeViewContainer()->view()->hiddenFilesShown(), hidden.checked);
    actions.trigger(QStringLiteral("no_such_action"));

    // Undo (AI9e): what the commands wrote down for the folder goes back to before the agent's
    // first change there; a command that changes no style records nothing.
    DolphinView *agentView = m_mainWindow->activeViewContainer()->view();
    WhaleAiChangeLog *log = WhaleAiChangeLog::of(m_mainWindow.data());
    log->clear();
    const DolphinView::Mode modeBefore = agentView->viewMode();
    const QByteArray sortBefore = agentView->sortRole();
    const Qt::SortOrder orderBefore = agentView->sortOrder();
    actions.trigger(QStringLiteral("go_up"));
    QCOMPARE(log->count(), 0); // another folder, no style changed
    actions.trigger(QStringLiteral("go_back"));
    QTRY_COMPARE(agentView->url(), testDir->url());
    actions.trigger(modeBefore == DolphinView::DetailsView ? QStringLiteral("icons") : QStringLiteral("details"));
    actions.trigger(QStringLiteral("sort_by_size"));
    QCOMPARE(log->count(), 1);
    QVERIFY(agentView->viewMode() != modeBefore);
    QCOMPARE(agentView->sortRole(), QByteArray("size"));
    panel->undoAgentChanges();
    QCOMPARE(log->count(), 0);
    QCOMPARE(agentView->viewMode(), modeBefore);
    QCOMPARE(agentView->sortRole(), sortBefore);
    QCOMPARE(agentView->sortOrder(), orderBefore);

    // A view can be chosen only in split view.
    QVERIFY(!actions.activatePane(1));
    QCOMPARE(actions.activePane(), -1);
    auto tabPage = m_mainWindow->findChild<DolphinTabWidget *>("tabWidget")->currentTabPage();
    tabPage->setSplitViewEnabled(true, WithoutAnimation);
    QVERIFY(actions.activatePane(1));
    QCOMPARE(m_mainWindow->activeViewContainer(), tabPage->secondaryViewContainer());
    QCOMPARE(actions.activePane(), 1);
    QVERIFY(actions.activatePane(0));
    QCOMPARE(m_mainWindow->activeViewContainer(), tabPage->primaryViewContainer());
}
void DolphinMainWindowTest::testAiSettingsTools()
{
    // The settings of the agent's back channel (AI9d): an allow-list, applied as the dialog does.
    QScopedPointer<TestDir> testDir{new TestDir()};
    testDir->createFile(QStringLiteral("a.txt"));
    m_mainWindow->openDirectories({testDir->url()}, false);
    m_mainWindow->showNormal();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
    auto *panel = m_mainWindow->findChild<WhaleAiPanel *>();
    QVERIFY(panel);
    QHash<QString, WhaleAiWindowTool> tools;
    for (const WhaleAiWindowTool &tool : panel->viewActions().windowTools) {
        tools.insert(tool.name, tool);
    }
    QVERIFY(tools.contains(QStringLiteral("list_settings")) && tools.contains(QStringLiteral("set_setting")));
    auto call = [&tools](const QString &name, const QJsonObject &arguments, bool *error, QString *notice = nullptr) {
        QString text;
        *error = false;
        const QJsonObject result = tools.value(name).call(arguments, error, &text);
        if (notice) {
            *notice = text;
        }
        return result;
    };
    bool error = false;
    QString notice;

    // Only the allow-list: no confirmations, no home folder, no internal entries.
    const QStringList keys = WhaleAiSettingsTools::keys();
    QVERIFY(keys.size() > 50);
    QVERIFY(keys.contains(QStringLiteral("General/ShowStatusBar")));
    QVERIFY(keys.contains(QStringLiteral("IconsMode/IconSize")));
    for (const QString &key : keys) {
        QVERIFY2(!key.contains(QLatin1String("Confirm")) && !key.contains(QLatin1String("HomeUrl")) && !key.contains(QLatin1String("Version")),
                 qPrintable(key));
    }
    // Every entry exists in the .kcfg files, and the choices of the enums are theirs, in their order.
    QHash<QString, QStringList> kcfgEntries; // key -> choices
    const QStringList kcfgFiles{QStringLiteral("settings/dolphin_generalsettings.kcfg"),
                                QStringLiteral("settings/dolphin_contentdisplaysettings.kcfg"),
                                QStringLiteral("settings/dolphin_detailsmodesettings.kcfg"),
                                QStringLiteral("settings/dolphin_iconsmodesettings.kcfg"),
                                QStringLiteral("settings/dolphin_compactmodesettings.kcfg"),
                                QStringLiteral("settings/dolphin_contextmenusettings.kcfg"),
                                QStringLiteral("panels/folders/dolphin_folderspanelsettings.kcfg"),
                                QStringLiteral("panels/places/dolphin_placespanelsettings.kcfg")};
    for (const QString &name : kcfgFiles) {
        QFile file(QStringLiteral(QT_TESTCASE_SOURCEDIR "/../") + name);
        QVERIFY2(file.open(QIODevice::ReadOnly), qPrintable(file.fileName()));
        QXmlStreamReader xml(&file);
        QString group;
        QString entry;
        while (!xml.atEnd()) {
            if (xml.readNext() != QXmlStreamReader::StartElement) {
                continue;
            }
            if (xml.name() == QLatin1String("group")) {
                group = xml.attributes().value(QLatin1String("name")).toString();
            } else if (xml.name() == QLatin1String("entry")) {
                entry = group + QLatin1Char('/') + xml.attributes().value(QLatin1String("name")).toString();
                kcfgEntries.insert(entry, {});
            } else if (xml.name() == QLatin1String("choice")) {
                kcfgEntries[entry].append(xml.attributes().value(QLatin1String("name")).toString());
            }
        }
    }
    for (const QString &key : keys) {
        QVERIFY2(kcfgEntries.contains(key), qPrintable(key));
        QCOMPARE(WhaleAiSettingsTools::choices(key), kcfgEntries.value(key));
    }

    QJsonObject listed = call(QStringLiteral("list_settings"), {{QStringLiteral("filter"), QStringLiteral("statusbar")}}, &error);
    QVERIFY(!error);
    const QJsonArray found = listed.value(QLatin1String("settings")).toArray();
    QVERIFY(!found.isEmpty());
    QJsonObject statusBar;
    for (const QJsonValue &entry : found) {
        if (entry.toObject().value(QLatin1String("key")).toString() == QLatin1String("General/ShowStatusBar")) {
            statusBar = entry.toObject();
        }
    }
    QCOMPARE(statusBar.value(QLatin1String("type")).toString(), QStringLiteral("enum"));
    QVERIFY(statusBar.value(QLatin1String("choices")).toArray().contains(QStringLiteral("Disabled")));
    QCOMPARE(statusBar.value(QLatin1String("applies")).toString(), QStringLiteral("now"));
    const QString previous = statusBar.value(QLatin1String("value")).toString();
    auto listedValue = [&] {
        bool unused = false;
        const QJsonArray all = call(QStringLiteral("list_settings"), {{QStringLiteral("filter"), QStringLiteral("General/ShowStatusBar")}}, &unused)
                                   .value(QLatin1String("settings"))
                                   .toArray();
        return all.isEmpty() ? QString() : all.first().toObject().value(QLatin1String("value")).toString();
    };

    // Wrong keys and values: errors, nothing changes.
    call(QStringLiteral("set_setting"),
         {{QStringLiteral("key"), QStringLiteral("General/ConfirmClosingMultipleTabs")}, {QStringLiteral("value"), false}},
         &error);
    QVERIFY(error);
    call(QStringLiteral("set_setting"),
         {{QStringLiteral("key"), QStringLiteral("General/ShowStatusBar")}, {QStringLiteral("value"), QStringLiteral("Huge")}},
         &error);
    QVERIFY(error);
    call(QStringLiteral("set_setting"), {{QStringLiteral("key"), QStringLiteral("General/ShowZoomSlider")}, {QStringLiteral("value"), 1}}, &error);
    QVERIFY(error);
    call(QStringLiteral("set_setting"), {{QStringLiteral("key"), QStringLiteral("IconsMode/IconSize")}, {QStringLiteral("value"), 1.5}}, &error);
    QVERIFY(error);

    // A change applies at once, as the dialog's Apply: the status bar goes, and comes back.
    auto *statusBarWidget = m_mainWindow->activeViewContainer()->findChild<DolphinStatusBar *>();
    QVERIFY(statusBarWidget);
    QJsonObject result = call(QStringLiteral("set_setting"),
                              {{QStringLiteral("key"), QStringLiteral("General/ShowStatusBar")}, {QStringLiteral("value"), QStringLiteral("Disabled")}},
                              &error,
                              &notice);
    QVERIFY2(!error, qPrintable(QJsonDocument(result).toJson()));
    QCOMPARE(result.value(QLatin1String("value")).toString(), QStringLiteral("Disabled"));
    QCOMPARE(result.value(QLatin1String("previous")).toString(), previous);
    QVERIFY(!notice.isEmpty());
    QCOMPARE(GeneralSettings::showStatusBar(), int(GeneralSettings::EnumShowStatusBar::Disabled));
    QTRY_VERIFY(!statusBarWidget->isVisible());
    // The same value again: nothing to do, no transcript line.
    result = call(QStringLiteral("set_setting"),
                  {{QStringLiteral("key"), QStringLiteral("general/showstatusbar")}, {QStringLiteral("value"), QStringLiteral("disabled")}},
                  &error,
                  &notice);
    QVERIFY(!error);
    QVERIFY(result.value(QLatin1String("unchanged")).toBool());
    QVERIFY(notice.isEmpty());
    call(QStringLiteral("set_setting"), {{QStringLiteral("key"), QStringLiteral("General/ShowStatusBar")}, {QStringLiteral("value"), previous}}, &error);
    QVERIFY(!error);
    QTRY_VERIFY(statusBarWidget->isVisible());

    // Undo (AI9e): back to the value before the agent's first change, also after several.
    WhaleAiChangeLog::of(m_mainWindow.data())->clear();
    call(QStringLiteral("set_setting"),
         {{QStringLiteral("key"), QStringLiteral("General/ShowStatusBar")}, {QStringLiteral("value"), QStringLiteral("Small")}},
         &error);
    QVERIFY(!error);
    call(QStringLiteral("set_setting"),
         {{QStringLiteral("key"), QStringLiteral("General/ShowStatusBar")}, {QStringLiteral("value"), QStringLiteral("Disabled")}},
         &error);
    QVERIFY(!error);
    QTRY_VERIFY(!statusBarWidget->isVisible());
    QCOMPARE(WhaleAiChangeLog::of(m_mainWindow.data())->count(), 1);
    panel->undoAgentChanges();
    QCOMPARE(WhaleAiChangeLog::of(m_mainWindow.data())->count(), 0);
    QCOMPARE(listedValue(), previous);
    QTRY_VERIFY(statusBarWidget->isVisible());

    // Booleans; and an entry that acts next time says so.
    const bool zoomSlider = GeneralSettings::showZoomSlider();
    call(QStringLiteral("set_setting"), {{QStringLiteral("key"), QStringLiteral("General/ShowZoomSlider")}, {QStringLiteral("value"), !zoomSlider}}, &error);
    QVERIFY(!error);
    QCOMPARE(GeneralSettings::showZoomSlider(), !zoomSlider);
    call(QStringLiteral("set_setting"), {{QStringLiteral("key"), QStringLiteral("General/ShowZoomSlider")}, {QStringLiteral("value"), zoomSlider}}, &error);
    QVERIFY(!error);
    listed = call(QStringLiteral("list_settings"), {{QStringLiteral("filter"), QStringLiteral("SplitViewAtStartup")}}, &error);
    QCOMPARE(listed.value(QLatin1String("settings")).toArray().first().toObject().value(QLatin1String("applies")).toString(), QStringLiteral("next time"));
}

void DolphinMainWindowTest::testAiProfileTools()
{
    // The profiles of the agent's back channel (AI9e4): applying and saving can be undone.
    QScopedPointer<TestDir> testDir{new TestDir()};
    testDir->createFile(QStringLiteral("a.txt"));
    m_mainWindow->openDirectories({testDir->url()}, false);
    m_mainWindow->showNormal();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
    auto *panel = m_mainWindow->findChild<WhaleAiPanel *>();
    QVERIFY(panel);
    QHash<QString, WhaleAiWindowTool> tools;
    for (const WhaleAiWindowTool &tool : panel->viewActions().windowTools) {
        tools.insert(tool.name, tool);
    }
    auto call = [&tools](const QString &name, const QJsonObject &arguments, bool *error, QString *notice = nullptr) {
        QString text;
        *error = false;
        const QJsonObject result = tools.value(name).call(arguments, error, &text);
        if (notice) {
            *notice = text;
        }
        return result;
    };
    bool error = false;
    QString notice;
    WhaleAiChangeLog *log = WhaleAiChangeLog::of(m_mainWindow.data());
    log->clear();

    call(QStringLiteral("apply_profile"), {{QStringLiteral("profile"), QStringLiteral("no such profile")}}, &error);
    QVERIFY(error);
    call(QStringLiteral("save_profile"), {{QStringLiteral("name"), QString()}}, &error);
    QVERIFY(error);
    QCOMPARE(log->count(), 0);

    // Save the window in the details view as a new profile; again under that name replaces it.
    DolphinView *view = m_mainWindow->activeViewContainer()->view();
    view->setViewMode(DolphinView::DetailsView);
    const int before = WhaleStyles::self()->store().styles().size();
    QJsonObject saved = call(QStringLiteral("save_profile"), {{QStringLiteral("name"), QStringLiteral("Agent Test")}}, &error, &notice);
    QVERIFY(!error);
    QVERIFY(notice.contains(QLatin1String("Agent Test")));
    QCOMPARE(saved.value(QLatin1String("replaced")).toBool(), false);
    QCOMPARE(WhaleStyles::self()->store().styles().size(), before + 1);
    saved = call(QStringLiteral("save_profile"), {{QStringLiteral("name"), QStringLiteral("agent test")}}, &error);
    QVERIFY(!error);
    QCOMPARE(saved.value(QLatin1String("replaced")).toBool(), true);
    QCOMPARE(WhaleStyles::self()->store().styles().size(), before + 1);
    QCOMPARE(log->count(), 1);
    bool listed = false;
    for (const QJsonValue &profile : call(QStringLiteral("list_profiles"), {}, &error).value(QLatin1String("profiles")).toArray()) {
        listed = listed || profile.toObject().value(QLatin1String("name")).toString() == QLatin1String("Agent Test");
    }
    QVERIFY(listed);

    // Apply it to the window in the icons view: details again.
    view->setViewMode(DolphinView::IconsView);
    call(QStringLiteral("apply_profile"), {{QStringLiteral("profile"), QStringLiteral("Agent Test")}}, &error, &notice);
    QVERIFY(!error);
    QTRY_COMPARE(m_mainWindow->activeViewContainer()->view()->viewMode(), DolphinView::DetailsView);
    QCOMPARE(log->count(), 2);

    // Undo, newest first: the window's look before the profile, then the profiles before the save.
    panel->undoAgentChanges();
    QCOMPARE(log->count(), 0);
    QTRY_COMPARE(m_mainWindow->activeViewContainer()->view()->viewMode(), DolphinView::IconsView);
    QCOMPARE(WhaleStyles::self()->store().styles().size(), before);
}

void DolphinMainWindowTest::testAiWindowTools()
{
    // The window tools of the agent (AI9): what the commands of the window do not cover.
    QScopedPointer<TestDir> testDir{new TestDir()};
    QImage image(16, 16, QImage::Format_RGB32);
    image.fill(Qt::red);
    QVERIFY(image.save(testDir->path() + QStringLiteral("/a.png")));
    QVERIFY(image.save(testDir->path() + QStringLiteral("/b.png")));
    testDir->createFile(QStringLiteral("c.txt"));
    m_mainWindow->openDirectories({testDir->url()}, false);
    m_mainWindow->showNormal();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
    DolphinView *view = m_mainWindow->activeViewContainer()->view();
    QTRY_COMPARE(view->items().count(), 3);

    auto *panel = m_mainWindow->findChild<WhaleAiPanel *>();
    QVERIFY(panel);
    QHash<QString, WhaleAiWindowTool> tools;
    for (const WhaleAiWindowTool &tool : panel->viewActions().windowTools) {
        tools.insert(tool.name, tool);
    }
    QCOMPARE(QSet<QString>(tools.keyBegin(), tools.keyEnd()),
             QSet<QString>(WhaleAiMcpServer::windowToolNames().cbegin(), WhaleAiMcpServer::windowToolNames().cend()));
    {
        // Every schema with several optional properties lists their order: local models only
        // accept properties in schema order, and QJsonObject would send them sorted.
        WhaleAiMcpServer server;
        server.setViewActions(panel->viewActions());
        const QJsonArray all =
            server
                .handle(
                    {{QStringLiteral("jsonrpc"), QStringLiteral("2.0")}, {QStringLiteral("id"), 1}, {QStringLiteral("method"), QStringLiteral("tools/list")}})
                .value(QLatin1String("result"))
                .toObject()
                .value(QLatin1String("tools"))
                .toArray();
        QVERIFY(all.size() > tools.size());
        QCOMPARE(WhaleAiMcpServer::unorderedSchemas(all), QStringList());
    }
    auto call = [&tools](const QString &name, const QJsonObject &arguments, bool *error, QString *notice = nullptr) {
        QString text;
        *error = false;
        const QJsonObject result = tools.value(name).call(arguments, error, &text);
        if (notice) {
            *notice = text;
        }
        return result;
    };
    bool error = false;
    QString notice;

    // State: window, panels, split view, messages, viewer.
    QJsonObject state = call(QStringLiteral("get_window_state"), {}, &error);
    QVERIFY(!error);
    QCOMPARE(state.value(QLatin1String("window")).toObject().value(QLatin1String("state")).toString(), QStringLiteral("normal"));
    QCOMPARE(state.value(QLatin1String("splitView")).toObject().value(QLatin1String("enabled")).toBool(), false);
    QVERIFY(state.value(QLatin1String("messages")).toArray().isEmpty());
    QCOMPARE(state.value(QLatin1String("viewer")).toObject().value(QLatin1String("open")).toBool(), false);
    QStringList panelIds;
    for (const QJsonValue &entry : state.value(QLatin1String("panels")).toArray()) {
        panelIds.append(entry.toObject().value(QLatin1String("id")).toString());
    }
    QVERIFY(panelIds.contains(QStringLiteral("places")));
    QVERIFY(panelIds.contains(QStringLiteral("ai")));
    // The views: folder, mode and sorting, so the agent can report what the user sees (AI10).
    const QJsonArray viewStates = state.value(QLatin1String("views")).toArray();
    QCOMPARE(viewStates.size(), 1);
    QCOMPARE(viewStates.first().toObject().value(QLatin1String("folder")).toString(), testDir->path());
    QCOMPARE(viewStates.first().toObject().value(QLatin1String("sort")).toObject().value(QLatin1String("by")).toString(), QStringLiteral("name"));
    QVERIFY(viewStates.first().toObject().contains(QLatin1String("grouped")));
    QVERIFY(viewStates.first().toObject().contains(QLatin1String("previews")));
    QCOMPARE(viewStates.first().toObject().value(QLatin1String("filter")).toObject().value(QLatin1String("text")).toString(), QString());
    // Tabs (AI9c): one, with its folder; the profile applied last (none in a fresh profile, or one).
    const QJsonObject tabState = state.value(QLatin1String("tabs")).toObject();
    QCOMPARE(tabState.value(QLatin1String("current")).toInt(), 0);
    QCOMPARE(tabState.value(QLatin1String("list")).toArray().size(), 1);
    QCOMPARE(tabState.value(QLatin1String("list")).toArray().first().toObject().value(QLatin1String("folders")).toArray().first().toString(), testDir->path());
    QVERIFY(state.contains(QLatin1String("lastProfile")));
    // A filter shows in the view's state.
    view->setNameFilter(QStringLiteral("png"));
    QCOMPARE(call(QStringLiteral("get_window_state"), {}, &error)
                 .value(QLatin1String("views"))
                 .toArray()
                 .first()
                 .toObject()
                 .value(QLatin1String("filter"))
                 .toObject()
                 .value(QLatin1String("text"))
                 .toString(),
             QStringLiteral("png"));
    view->setNameFilter(QString());
    QTRY_COMPARE(view->items().count(), 3);

    // set_filter (AI9e3): as typing into the filter bar; empty clears and closes it.
    QJsonObject filtered = call(QStringLiteral("set_filter"), {{QStringLiteral("text"), QStringLiteral(".png")}}, &error, &notice);
    QVERIFY(!error);
    QVERIFY(notice.contains(QLatin1String(".png")));
    QVERIFY(m_mainWindow->activeViewContainer()->isFilterBarVisible());
    QTRY_COMPARE(view->items().count(), 2);
    QCOMPARE(view->nameFilter(), QStringLiteral(".png"));
    QCOMPARE(filtered.value(QLatin1String("filter")).toObject().value(QLatin1String("text")).toString(), QStringLiteral(".png"));
    call(QStringLiteral("set_filter"), {{QStringLiteral("text"), 3}}, &error);
    QVERIFY(error);
    call(QStringLiteral("set_filter"), {{QStringLiteral("text"), QString()}}, &error, &notice);
    QVERIFY(!error);
    QVERIFY(!m_mainWindow->activeViewContainer()->isFilterBarVisible());
    QTRY_COMPARE(view->items().count(), 3);

    // Items in the order shown, with sizes; read-only, no transcript line.
    view->setSortRole("size");
    view->setSortOrder(Qt::DescendingOrder);
    QJsonObject listed = call(QStringLiteral("list_items"), {}, &error, &notice);
    QVERIFY(!error);
    QVERIFY(notice.isEmpty());
    QCOMPARE(listed.value(QLatin1String("sort")).toObject().value(QLatin1String("by")).toString(), QStringLiteral("size"));
    QCOMPARE(listed.value(QLatin1String("sort")).toObject().value(QLatin1String("order")).toString(), QStringLiteral("descending"));
    QJsonArray listedItems = listed.value(QLatin1String("items")).toArray();
    QCOMPARE(listedItems.size(), 3);
    QStringList listedNames;
    for (const QJsonValue &entry : listedItems) {
        listedNames.append(entry.toObject().value(QLatin1String("name")).toString());
        QVERIFY(entry.toObject().contains(QLatin1String("size")));
        QVERIFY(entry.toObject().contains(QLatin1String("modified")));
    }
    QCOMPARE(listedNames.last(), QStringLiteral("c.txt")); // empty, so the smallest
    QCOMPARE(listed.value(QLatin1String("truncated")).toBool(), false);
    listed = call(QStringLiteral("list_items"), {{QStringLiteral("offset"), 1}, {QStringLiteral("limit"), 1}}, &error);
    QVERIFY(!error);
    QCOMPARE(listed.value(QLatin1String("items")).toArray().size(), 1);
    QCOMPARE(listed.value(QLatin1String("items")).toArray().first().toObject().value(QLatin1String("name")).toString(), listedNames.at(1));
    QCOMPARE(listed.value(QLatin1String("truncated")).toBool(), true);
    call(QStringLiteral("list_items"), {{QStringLiteral("view"), QStringLiteral("right")}}, &error);
    QVERIFY(error);
    view->setSortRole("text");
    view->setSortOrder(Qt::AscendingOrder);

    // Window: a size; no minimizing.
    call(QStringLiteral("set_window_state"), {{QStringLiteral("width"), 700}, {QStringLiteral("height"), 500}}, &error, &notice);
    QVERIFY(!error);
    QTRY_COMPARE(m_mainWindow->size(), QSize(700, 500));
    QVERIFY(notice.contains(QLatin1String("700")));
    call(QStringLiteral("set_window_state"), {{QStringLiteral("state"), QStringLiteral("minimized")}}, &error);
    QVERIFY(error);
    QVERIFY(!m_mainWindow->isMinimized());
    call(QStringLiteral("set_window_state"), {{QStringLiteral("width"), 900}}, &error);
    QVERIFY(error);

    // Panel width: only a visible panel.
    auto *places = m_mainWindow->findChild<QDockWidget *>(QStringLiteral("placesDock"));
    QVERIFY(places);
    places->show();
    QTRY_VERIFY(places->isVisible());
    call(QStringLiteral("set_panel_width"), {{QStringLiteral("panel"), QStringLiteral("places")}, {QStringLiteral("width"), 250}}, &error, &notice);
    QVERIFY(!error);
    QTRY_COMPARE(places->width(), 250);
    places->hide();
    call(QStringLiteral("set_panel_width"), {{QStringLiteral("panel"), QStringLiteral("places")}, {QStringLiteral("width"), 200}}, &error);
    QVERIFY(error);
    call(QStringLiteral("set_panel_width"), {{QStringLiteral("panel"), QStringLiteral("nope")}, {QStringLiteral("width"), 200}}, &error);
    QVERIFY(error);

    // Split view, with room for it: panels left open by tests before (saved with the window)
    // would leave the views too narrow for their share.
    for (QDockWidget *dock : m_mainWindow->findChildren<QDockWidget *>()) {
        dock->hide();
    }
    QTRY_COMPARE(m_mainWindow->centralWidget()->width(), m_mainWindow->width());
    call(QStringLiteral("set_split_ratio"), {{QStringLiteral("leftShare"), 0.3}}, &error);
    QVERIFY(error);
    DolphinTabPage *tabPage = m_mainWindow->findChild<DolphinTabWidget *>("tabWidget")->currentTabPage();
    tabPage->setSplitViewEnabled(true, WithoutAnimation);
    QTRY_VERIFY(tabPage->secondaryViewContainer() && tabPage->secondaryViewContainer()->isVisible());
    call(QStringLiteral("set_split_ratio"), {{QStringLiteral("leftShare"), 0.3}}, &error, &notice);
    QVERIFY(!error);
    auto leftShare = [&] {
        bool unused = false;
        return call(QStringLiteral("get_window_state"), {}, &unused).value(QLatin1String("splitView")).toObject().value(QLatin1String("leftShare")).toDouble();
    };
    QTRY_VERIFY(qAbs(leftShare() - 0.3) < 0.03);
    call(QStringLiteral("set_split_ratio"), {{QStringLiteral("leftShare"), 0.95}}, &error);
    QVERIFY(error);

    // Messages: listed with their view, closed like their close button.
    DolphinViewContainer *right = tabPage->secondaryViewContainer();
    right->showMessage(QStringLiteral("Something happened"), KMessageWidget::Warning);
    QTRY_VERIFY(!call(QStringLiteral("get_window_state"), {}, &error).value(QLatin1String("messages")).toArray().isEmpty());
    state = call(QStringLiteral("get_window_state"), {}, &error);
    const QJsonObject message = state.value(QLatin1String("messages")).toArray().first().toObject();
    QCOMPARE(message.value(QLatin1String("view")).toString(), QStringLiteral("right"));
    QCOMPARE(message.value(QLatin1String("text")).toString(), QStringLiteral("Something happened"));
    call(QStringLiteral("dismiss_message"), {{QStringLiteral("view"), QStringLiteral("left")}}, &error);
    QVERIFY(error);
    call(QStringLiteral("dismiss_message"), {{QStringLiteral("view"), QStringLiteral("right")}}, &error, &notice);
    QVERIFY(!error);
    QTRY_VERIFY(call(QStringLiteral("get_window_state"), {}, &error).value(QLatin1String("messages")).toArray().isEmpty());
    tabPage->setSplitViewEnabled(false, WithoutAnimation);

    // Viewer: an image of the active view's folder, paging, closing; not a text file.
    call(QStringLiteral("control_viewer"), {{QStringLiteral("action"), QStringLiteral("next")}}, &error);
    QVERIFY(error);
    call(QStringLiteral("open_in_viewer"), {{QStringLiteral("item"), QStringLiteral("c.txt")}}, &error);
    QVERIFY(error);
    call(QStringLiteral("open_in_viewer"), {{QStringLiteral("item"), QStringLiteral("missing.png")}}, &error);
    QVERIFY(error);
    state = call(QStringLiteral("open_in_viewer"), {{QStringLiteral("item"), QStringLiteral("a.png")}}, &error, &notice);
    QVERIFY2(!error, qPrintable(QJsonDocument(state).toJson()));
    QVERIFY(WhaleViewer::instance());
    QCOMPARE(state.value(QLatin1String("file")).toString(), testDir->path() + QStringLiteral("/a.png"));
    state = call(QStringLiteral("control_viewer"), {{QStringLiteral("action"), QStringLiteral("next")}}, &error, &notice);
    QVERIFY(!error);
    QCOMPARE(state.value(QLatin1String("file")).toString(), testDir->path() + QStringLiteral("/b.png"));
    QVERIFY(notice.contains(QLatin1String("b.png")));
    call(QStringLiteral("control_viewer"), {{QStringLiteral("action"), QStringLiteral("pause")}}, &error);
    QVERIFY(error);
    call(QStringLiteral("control_viewer"), {{QStringLiteral("action"), QStringLiteral("close")}}, &error);
    QVERIFY(!error);
    QTRY_VERIFY(!WhaleViewer::instance());
}
