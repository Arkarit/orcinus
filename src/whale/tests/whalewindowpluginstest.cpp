/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

// Window plugins (#35, P3): loading, enabling, panels, actions, menus and the window context,
// with the test modules of plugins/testwindow.

#include "whalewindowplugins.h"
#include "config-dolphin.h"
#include "dolphin_generalsettings.h"
#include "dolphindockwidget.h"
#include "dolphinmainwindow.h"
#include "dolphintabpage.h"
#include "dolphintabwidget.h"
#include "dolphinviewcontainer.h"
#include "kitemviews/kfileitemmodel.h"
#include "kitemviews/kitemlistcontainer.h"
#include "kitemviews/kitemlistcontroller.h"
#include "orcinus/aitool.h"
#include "orcinus/windowcontext.h"
#include "orcinus/windowextension.h"
#include "settings/dolphinsettingsdialog.h"
#include "settings/interface/panelsettingspage.h"
#include "testdir.h"
#include "testhelpers.h"
#include "views/dolphinview.h"
#include "views/versioncontrol/kversioncontrolplugin.h"
#include "views/versioncontrol/versioncontrolobserver.h"
#include "whaleaimcpserver.h"
#include "whaleaitoolpermissions.h"
#include "whaleaiwindowtools.h"
#include "whalepluginmetadata.h"
#include "whalepluginregistry.h"
#include "whalepluginssettingspage.h"
#include "whalestyleelement.h"
#include "whalestyleelements.h"
#include "whaleviewregistry.h"

#include <KActionCollection>
#include <KConfigGroup>
#include <KFileItem>
#include <KLocalizedString>
#include <KSharedConfig>
#include <KXMLGUIFactory>

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QJsonArray>
#include <QJsonObject>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTabWidget>
#include <QTest>

namespace
{
const QString testId = QStringLiteral("orcinus_testwindow");
const QString offId = QStringLiteral("orcinus_testwindow_off");

// The IDs of the test modules in @p list.
QStringList ids(const QList<KPluginMetaData> &list)
{
    QStringList result;
    for (const KPluginMetaData &metaData : list) {
        if (metaData.pluginId().startsWith(QLatin1String("orcinus_testwindow"))) {
            result.append(metaData.pluginId());
        }
    }
    return result;
}

void setEnabled(const QString &pluginId, std::optional<bool> enabled)
{
    KConfigGroup group = WhalePluginMetaData::enabledStateConfig();
    const QString key = pluginId + QStringLiteral("Enabled");
    if (enabled) {
        group.writeEntry(key, *enabled);
    } else {
        group.deleteEntry(key);
    }
    group.sync();
}
}

class WhaleWindowPluginsTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void init();
    void cleanup();

    void testOnlyCompatibleEnabledModulesAreLoaded();
    void testTheConfigurationEnablesAndDisables();
    void testDisabledViewPluginsAreNotListed();
    void testSettingsPageListsPlugins();
    void testTheModuleProvidesItsVersionControlPlugin();

    void testActionsAreRegisteredWithTheirDefaultShortcuts();
    void testTheMenuComesBeforeSettings();
    void testThePanelIsCreatedWhenShown();
    void testTheContextFollowsTheActiveView();
    void testSelectItemsReplacesTheSelection();
    void testSelectItemsAfterOpeningAFolder();
    void testRevealExpands();
    void testRevealCollapsesOnlyItsOwnFolders();
    void testRevealGoesToTheFolder();
    void testRevealAfterOpenUrl();
    void testRevealLeavesTheUsersSelection();
    void testOpenUrlTargets();
    void testClosingTheWindowWithAShownPanel();
    void testProfilesShowAndHideThePanel();
    void testTheAgentSeesAndSizesThePanel();
    void testPluginSettings();
    void testPanelSettings();
    void testClosingTheWindowWithOpenSettings();
    void testAiToolsOfThePlugin();
    void testAiToolNames();
    void testAiToolsSettings();
    void testAskAi();

private:
    bool showMainWindow();
    WhaleWindowPlugins *plugins() const;
    Orcinus::WindowExtension *extension() const;
    QDockWidget *dock() const;

    QTemporaryDir m_tmpHome;
    QScopedPointer<TestDir> m_dir;
    QScopedPointer<DolphinMainWindow> m_mainWindow;
};

void WhaleWindowPluginsTest::initTestCase()
{
    QVERIFY(m_tmpHome.isValid());
    QCoreApplication::setApplicationName(QStringLiteral(WHALE_COMPONENT));
    QCoreApplication::setOrganizationDomain(QStringLiteral(WHALE_ORG_DOMAIN));
    qputenv("HOME", m_tmpHome.path().toUtf8());
    QStandardPaths::setTestModeEnabled(true);
    TestHelpers::disableAnimations();
    TestHelpers::hideJobProgress();
    TestHelpers::openNewWindowsInSingleView();
    KLocalizedString::setApplicationDomain(TRANSLATION_DOMAIN);
    // Added, not replacing the paths: KIO finds its workers through them. Installed plugin
    // modules are therefore found as well; the tests only look at the test modules.
    QCoreApplication::addLibraryPath(QStringLiteral(WHALE_TEST_WINDOW_PLUGIN_DIR));
    QCoreApplication::addLibraryPath(QStringLiteral(WHALE_TEST_VIEW_PLUGIN_DIR));

    GeneralSettings::self()->setRememberOpenedTabs(false);
    GeneralSettings::self()->save();
}

void WhaleWindowPluginsTest::init()
{
    m_dir.reset(new TestDir());
    m_dir->createFile(QStringLiteral("a.txt"));
    m_dir->createFile(QStringLiteral("b.txt"));
    m_dir->createFile(QStringLiteral("sub/inner.txt"));
    m_dir->createFile(QStringLiteral("sub/other.txt"));
}

void WhaleWindowPluginsTest::cleanup()
{
    m_mainWindow.reset();
    m_dir.reset();
    setEnabled(testId, std::nullopt);
    setEnabled(offId, std::nullopt);
    setEnabled(QStringLiteral("whale_hello"), std::nullopt);
}

bool WhaleWindowPluginsTest::showMainWindow()
{
    m_mainWindow.reset(new DolphinMainWindow());
    m_mainWindow->openDirectories({m_dir->url()}, false);
    m_mainWindow->resize(1000, 700);
    m_mainWindow->show();
    if (!QTest::qWaitForWindowExposed(m_mainWindow.data())) {
        return false;
    }
    DolphinView *view = m_mainWindow->activeViewContainer()->view();
    const bool ok = QTest::qWaitFor(
        [view]() {
            return view->itemsCount() == 3;
        },
        5000);
    if (!ok) {
        qWarning() << "items" << view->itemsCount() << view->url();
    }
    return ok;
}

WhaleWindowPlugins *WhaleWindowPluginsTest::plugins() const
{
    return m_mainWindow->whaleWindowPlugins();
}

Orcinus::WindowExtension *WhaleWindowPluginsTest::extension() const
{
    const auto extensions = plugins()->extensions();
    for (Orcinus::WindowExtension *extension : extensions) {
        if (extension->objectName() == QLatin1String("orcinusTestExtension")) {
            return extension;
        }
    }
    return nullptr;
}

QDockWidget *WhaleWindowPluginsTest::dock() const
{
    return m_mainWindow->findChild<QDockWidget *>(QStringLiteral("plugin_orcinus_testwindow_testpanel"));
}

void WhaleWindowPluginsTest::testOnlyCompatibleEnabledModulesAreLoaded()
{
    QList<WhalePluginMetaData::Rejected> rejected;
    const QList<KPluginMetaData> compatible = WhalePluginMetaData::findCompatible(WhalePluginMetaData::moduleNamespace(), &rejected);
    QCOMPARE(ids(compatible), QStringList({testId, offId}));
    const auto wrongApi = std::find_if(rejected.cbegin(), rejected.cend(), [](const WhalePluginMetaData::Rejected &plugin) {
        return plugin.metaData.pluginId() == QLatin1String("orcinus_testwindow_wrongapi");
    });
    QVERIFY(wrongApi != rejected.cend());
    QVERIFY(wrongApi->reason.contains(QLatin1String("rebuild the plugin")));

    WhalePluginRegistry registry;
    QCOMPARE(ids(registry.modules()), QStringList({testId}));
    const auto windowPlugins = registry.windowPlugins();
    const auto test = std::find_if(windowPlugins.cbegin(), windowPlugins.cend(), [](const WhalePluginRegistry::WindowPluginEntry &entry) {
        return entry.pluginId == testId;
    });
    QVERIFY(test != windowPlugins.cend());
    QVERIFY(test->plugin);
    // Loaded once.
    QCOMPARE(registry.windowPlugins().size(), windowPlugins.size());
}

void WhaleWindowPluginsTest::testTheConfigurationEnablesAndDisables()
{
    setEnabled(testId, false);
    setEnabled(offId, true);
    WhalePluginRegistry registry;
    QCOMPARE(ids(registry.modules()), QStringList({offId}));
}

void WhaleWindowPluginsTest::testDisabledViewPluginsAreNotListed()
{
    {
        WhaleViewRegistry registry;
        QVERIFY(registry.pluginMetaData(QStringLiteral("whale_hello")).isValid());
    }
    setEnabled(QStringLiteral("whale_hello"), false);
    WhaleViewRegistry registry;
    QVERIFY(!registry.pluginMetaData(QStringLiteral("whale_hello")).isValid());
    QVERIFY(!registry.plugin(QStringLiteral("whale_hello")));
}

void WhaleWindowPluginsTest::testSettingsPageListsPlugins()
{
    WhalePluginRegistry::instance()->windowPlugins(); // loaded by the first window, before any settings
    WhalePluginsSettingsPage page;
    const auto *list = page.findChild<QListWidget *>(QStringLiteral("pluginList"));
    const auto itemOf = [list](const QString &pluginId) -> QListWidgetItem * {
        for (int row = 0; row < list->count(); ++row) {
            if (list->item(row)->data(Qt::UserRole).toString() == pluginId) {
                return list->item(row);
            }
        }
        return nullptr;
    };
    QVERIFY(itemOf(testId) && itemOf(offId) && itemOf(QStringLiteral("whale_hello")));
    QCOMPARE(itemOf(testId)->checkState(), Qt::Checked);
    QCOMPARE(itemOf(offId)->checkState(), Qt::Unchecked);
    // Of another API version: listed without a check box, with the reason.
    const QListWidgetItem *wrongApi = itemOf(QStringLiteral("orcinus_testwindow_wrongapi"));
    QVERIFY(wrongApi);
    QVERIFY(!wrongApi->data(Qt::CheckStateRole).isValid());
    const auto reasons = page.findChildren<QLabel *>(QStringLiteral("rejectedReason"));
    QVERIFY(std::any_of(reasons.cbegin(), reasons.cend(), [](const QLabel *label) {
        return label->text().contains(QLatin1String("rebuild the plugin"));
    }));
    // Applying without changes writes the current states, which keeps the defaults.
    page.applySettings();
    QCOMPARE(ids(WhalePluginRegistry().modules()), QStringList({testId}));

    QSignalSpy changed(&page, &SettingsPageBase::changed);
    itemOf(testId)->setCheckState(Qt::Unchecked);
    itemOf(offId)->setCheckState(Qt::Checked);
    QCOMPARE(changed.count(), 2);
    QCOMPARE(ids(WhalePluginRegistry().modules()), QStringList({testId})); // not applied yet
    page.applySettings();
    QCOMPARE(ids(WhalePluginRegistry().modules()), QStringList({offId}));
    page.restoreDefaults();
    page.applySettings();
    QCOMPARE(ids(WhalePluginRegistry().modules()), QStringList({testId}));
}

// E1: one module, one enable switch, also for its version control plugin; it is not listed on
// the Context Menu page (VersionControlObserver::availablePlugins()).
void WhaleWindowPluginsTest::testTheModuleProvidesItsVersionControlPlugin()
{
    m_dir->createDir(QStringLiteral("repo/.testwindowvcs"));
    const QUrl repo = QUrl::fromLocalFile(m_dir->path() + QStringLiteral("/repo"));
    const auto pluginFor = [&repo]() {
        VersionControlObserver observer;
        KVersionControlPlugin *plugin = observer.searchPlugin(repo);
        return plugin ? QString::fromLatin1(plugin->metaObject()->className()) : QString();
    };
    QVERIFY2(pluginFor().endsWith(QLatin1String("TestModuleVcsPlugin")), qPrintable(pluginFor()));

    setEnabled(testId, false);
    QCOMPARE(pluginFor(), QString());

    const auto available = VersionControlObserver::availablePlugins();
    for (const KPluginMetaData &metaData : available) {
        QVERIFY(!metaData.pluginId().startsWith(QLatin1String("orcinus_testwindow")));
    }
}

void WhaleWindowPluginsTest::testActionsAreRegisteredWithTheirDefaultShortcuts()
{
    QVERIFY(showMainWindow());
    KActionCollection *collection = m_mainWindow->actionCollection();

    QAction *hello = collection->action(QStringLiteral("plugin_orcinus_testwindow_hello"));
    QVERIFY(hello);
    QCOMPARE(hello->text(), QStringLiteral("Say Hello"));
    QCOMPARE(collection->defaultShortcut(hello), QKeySequence(Qt::CTRL | Qt::ALT | Qt::SHIFT | Qt::Key_H));
    QAction *refresh = collection->action(QStringLiteral("plugin_orcinus_testwindow_refresh"));
    QVERIFY(refresh);
    refresh->trigger(); // WindowContext::refreshItemStates() on all views of the window

    QAction *showPanel = collection->action(QStringLiteral("show_plugin_orcinus_testwindow_testpanel_panel"));
    QVERIFY(showPanel);
    QCOMPARE(collection->defaultShortcut(showPanel), QKeySequence(Qt::CTRL | Qt::ALT | Qt::SHIFT | Qt::Key_P));
    QVERIFY(plugins()->panelActions().contains(showPanel));
    // In the Panels menu.
    auto *panelsMenu = qobject_cast<KActionMenu *>(collection->action(QStringLiteral("panels")));
    QVERIFY(panelsMenu);
    QVERIFY(panelsMenu->menu()->actions().contains(showPanel));
}

void WhaleWindowPluginsTest::testTheMenuComesBeforeSettings()
{
    QVERIFY(showMainWindow());
    const QList<QAction *> menuBarActions = m_mainWindow->menuBar()->actions();
    int pluginIndex = -1;
    int settingsIndex = -1;
    for (int i = 0; i < menuBarActions.size(); ++i) {
        QMenu *menu = menuBarActions.at(i)->menu();
        if (!menu) {
            continue;
        }
        if (menu->objectName() == QLatin1String("plugin_orcinus_testwindow_menu")) {
            pluginIndex = i;
        } else if (menu == m_mainWindow->guiFactory()->container(QStringLiteral("settings"), m_mainWindow.data())) {
            settingsIndex = i;
        }
    }
    QVERIFY(pluginIndex >= 0);
    QVERIFY(settingsIndex >= 0);
    QCOMPARE(pluginIndex, settingsIndex - 1);

    QMenu *menu = menuBarActions.at(pluginIndex)->menu();
    QCOMPARE(menu->title(), QStringLiteral("Test Plugin"));
    const QList<QAction *> actions = menu->actions();
    QCOMPARE(actions.size(), 3);
    // Registering an action names it after its place in the action collection.
    QCOMPARE(actions.at(0)->objectName(), QStringLiteral("plugin_orcinus_testwindow_hello"));
    QVERIFY(actions.at(1)->isSeparator());
    QCOMPARE(actions.at(2)->objectName(), QStringLiteral("plugin_orcinus_testwindow_refresh"));

    // KXMLGUI rebuilding the menu bar (here: the GUI of the window again) puts the menu back
    // before "Settings".
    m_mainWindow->guiFactory()->removeClient(m_mainWindow.data());
    m_mainWindow->guiFactory()->addClient(m_mainWindow.data());
    const auto menuIndex = [this](const QString &objectName) {
        const QList<QAction *> actions = m_mainWindow->menuBar()->actions();
        for (int i = 0; i < actions.size(); ++i) {
            if (actions.at(i)->menu() && actions.at(i)->menu()->objectName() == objectName) {
                return i;
            }
        }
        return -1;
    };
    QTRY_COMPARE(menuIndex(QStringLiteral("plugin_orcinus_testwindow_menu")) + 1, menuIndex(QStringLiteral("settings")));

    // Rebuilding the menu bar does not add the menu twice.
    plugins()->plugMenus();
    int count = 0;
    const QList<QAction *> menus = m_mainWindow->menuBar()->actions();
    for (QAction *action : menus) {
        count += (action->menu() && action->menu()->objectName() == QLatin1String("plugin_orcinus_testwindow_menu")) ? 1 : 0;
    }
    QCOMPARE(count, 1);
}

void WhaleWindowPluginsTest::testThePanelIsCreatedWhenShown()
{
    QVERIFY(showMainWindow());
    QDockWidget *panelDock = dock();
    QVERIFY(panelDock);
    QVERIFY(!panelDock->isVisible());
    QVERIFY(!m_mainWindow->findChild<QObject *>(QStringLiteral("orcinusTestPanel")));

    panelDock->show();
    QTRY_VERIFY(panelDock->isVisible());
    QObject *panel = extension()->findChild<QObject *>(QStringLiteral("orcinusTestPanel"));
    QVERIFY(panel);
    auto *label = qobject_cast<QLabel *>(panelDock->widget());
    QVERIFY(label);
    QCOMPARE(label->objectName(), QStringLiteral("orcinusTestPanelLabel"));
    QCOMPARE(label->text(), m_dir->url().toString());
    QTRY_COMPARE(panel->property("activations").toInt(), 1);

    panelDock->hide();
    QTRY_COMPARE(panel->property("deactivations").toInt(), 1);
    panelDock->show();
    QTRY_COMPARE(panel->property("activations").toInt(), 2);
    // Still the same panel.
    QCOMPARE(extension()->findChildren<QObject *>(QStringLiteral("orcinusTestPanel")).size(), 1);
}

void WhaleWindowPluginsTest::testTheContextFollowsTheActiveView()
{
    QVERIFY(showMainWindow());
    Orcinus::WindowContext *context = plugins()->context();
    QVERIFY(context);
    QCOMPARE(context->url(), m_dir->url());
    QCOMPARE(context->window(), m_mainWindow.data());

    const QUrl sub = QUrl::fromLocalFile(m_dir->path() + QStringLiteral("/sub"));
    m_mainWindow->changeUrl(sub);
    QTRY_COMPARE(extension()->property("lastUrl").toUrl(), sub);
    QCOMPARE(context->url(), sub);

    // Another half of a split view becomes active: the context follows it.
    DolphinTabPage *tabPage = m_mainWindow->m_tabWidget->currentTabPage();
    tabPage->setSplitViewEnabled(true, WithoutAnimation, m_dir->url());
    QTRY_VERIFY(tabPage->splitViewEnabled());
    tabPage->secondaryViewContainer()->setActive(true);
    QTRY_COMPARE(context->url(), m_dir->url());
    QTRY_COMPARE(extension()->property("lastUrl").toUrl(), m_dir->url());
}

void WhaleWindowPluginsTest::testSelectItemsReplacesTheSelection()
{
    QVERIFY(showMainWindow());
    Orcinus::WindowContext *context = plugins()->context();
    DolphinView *view = m_mainWindow->activeViewContainer()->view();
    const QUrl a = QUrl::fromLocalFile(m_dir->path() + QStringLiteral("/a.txt"));
    const QUrl b = QUrl::fromLocalFile(m_dir->path() + QStringLiteral("/b.txt"));

    context->selectItems({a});
    QTRY_COMPARE(view->selectedItems().urlList(), QList<QUrl>({a}));
    QCOMPARE(context->selectedItems(), QList<QUrl>({a}));
    QTRY_COMPARE(extension()->property("lastSelection").value<QList<QUrl>>(), QList<QUrl>({a}));

    context->selectItems({b});
    QTRY_COMPARE(view->selectedItems().urlList(), QList<QUrl>({b}));
    QCOMPARE(view->currentItemUrl(), b);
}

void WhaleWindowPluginsTest::testSelectItemsAfterOpeningAFolder()
{
    QVERIFY(showMainWindow());
    Orcinus::WindowContext *context = plugins()->context();
    const QUrl sub = QUrl::fromLocalFile(m_dir->path() + QStringLiteral("/sub"));
    const QUrl inner = QUrl::fromLocalFile(m_dir->path() + QStringLiteral("/sub/inner.txt"));

    context->openUrl(sub);
    context->selectItems({inner});
    DolphinView *view = m_mainWindow->activeViewContainer()->view();
    QTRY_COMPARE(view->url(), sub);
    QTRY_COMPARE(view->selectedItems().urlList(), QList<QUrl>({inner}));
}

// #41: the view stays in its folder and expands down to the items, also to several at once.
void WhaleWindowPluginsTest::testRevealExpands()
{
    m_dir->createFile(QStringLiteral("sub/deep/x.txt"));
    m_dir->createFile(QStringLiteral("sub/other/y.txt"));
    QVERIFY(showMainWindow());
    Orcinus::WindowContext *context = plugins()->context();
    DolphinView *view = m_mainWindow->activeViewContainer()->view();
    view->setViewMode(DolphinView::DetailsView);
    const auto file = [this](const QString &path) {
        return QUrl::fromLocalFile(m_dir->path() + QLatin1Char('/') + path);
    };
    const QUrl x = file(QStringLiteral("sub/deep/x.txt"));
    const QUrl y = file(QStringLiteral("sub/other/y.txt"));
    const QUrl a = file(QStringLiteral("a.txt"));
    const auto selected = [view]() {
        const QList<QUrl> urls = view->selectedItems().urlList();
        return QSet<QUrl>(urls.cbegin(), urls.cend());
    };

    context->revealItems({x});
    QTRY_COMPARE(selected(), QSet<QUrl>({x}));
    QCOMPARE(view->currentItemUrl(), x);
    QCOMPARE(context->url(), m_dir->url());
    QTRY_COMPARE(extension()->property("lastSelection").value<QList<QUrl>>(), QList<QUrl>({x}));

    // The first one is the current item; the one that is not there is left out.
    context->revealItems({y, a, x, file(QStringLiteral("sub/gone.txt"))});
    QTRY_COMPARE(selected(), QSet<QUrl>({a, x, y}));
    QCOMPARE(view->currentItemUrl(), y);
    QCOMPARE(context->url(), m_dir->url());
    // Nothing of it is there: the selection stays.
    context->revealItems({file(QStringLiteral("sub/gone.txt"))});
    QTest::qWait(50);
    QCOMPARE(selected(), QSet<QUrl>({a, x, y}));
    // Without collapsing, the folders stay open.
    context->revealItems({a});
    QTRY_COMPARE(selected(), QSet<QUrl>({a}));
    QVERIFY(view->showsItem(x));
}

void WhaleWindowPluginsTest::testRevealCollapsesOnlyItsOwnFolders()
{
    m_dir->createFile(QStringLiteral("sub/deep/x.txt"));
    m_dir->createFile(QStringLiteral("sub/other/y.txt"));
    QVERIFY(showMainWindow());
    Orcinus::WindowContext *context = plugins()->context();
    DolphinView *view = m_mainWindow->activeViewContainer()->view();
    view->setViewMode(DolphinView::DetailsView);
    auto *model = qobject_cast<KFileItemModel *>(view->itemListContainer()->controller()->model());
    const auto file = [this](const QString &path) {
        return QUrl::fromLocalFile(m_dir->path() + QLatin1Char('/') + path);
    };
    const QUrl a = file(QStringLiteral("a.txt"));
    const QUrl sub = file(QStringLiteral("sub"));
    const QUrl deep = file(QStringLiteral("sub/deep"));
    const QUrl other = file(QStringLiteral("sub/other"));
    const QUrl x = file(QStringLiteral("sub/deep/x.txt"));
    const QUrl y = file(QStringLiteral("sub/other/y.txt"));
    constexpr auto mode = Orcinus::WindowContext::Reveal::ExpandAndCollapse;

    context->revealItems({x}, mode);
    QTRY_COMPARE(view->selectedItems().urlList(), QList<QUrl>({x}));
    QCOMPARE(model->expandedDirectories(), QSet<QUrl>({sub, deep}));
    // "sub" is still needed.
    context->revealItems({y}, mode);
    QTRY_COMPARE(view->selectedItems().urlList(), QList<QUrl>({y}));
    QCOMPARE(model->expandedDirectories(), QSet<QUrl>({sub, other}));
    context->revealItems({a}, mode);
    QTRY_COMPARE(view->selectedItems().urlList(), QList<QUrl>({a}));
    QCOMPARE(model->expandedDirectories(), QSet<QUrl>());

    // A folder the user expanded stays, and so does the one around it.
    context->revealItems({x}, mode);
    QTRY_COMPARE(view->selectedItems().urlList(), QList<QUrl>({x}));
    QVERIFY(model->setExpanded(model->index(other), true));
    QTRY_VERIFY(view->showsItem(y));
    context->revealItems({a}, mode);
    QTRY_COMPARE(view->selectedItems().urlList(), QList<QUrl>({a}));
    QCOMPARE(model->expandedDirectories(), QSet<QUrl>({sub, other}));

    // Collapsed and expanded again by the user: it is theirs now.
    QVERIFY(model->setExpanded(model->index(other), false));
    QVERIFY(model->setExpanded(model->index(sub), false));
    QVERIFY(model->setExpanded(model->index(sub), true));
    QTRY_VERIFY(view->showsItem(deep));
    context->revealItems({x}, mode);
    QTRY_COMPARE(view->selectedItems().urlList(), QList<QUrl>({x}));
    context->revealItems({a}, mode);
    QTRY_COMPARE(view->selectedItems().urlList(), QList<QUrl>({a}));
    QCOMPARE(model->expandedDirectories(), QSet<QUrl>({sub}));
}

// Where nothing can be expanded, or for an item elsewhere.
void WhaleWindowPluginsTest::testRevealGoesToTheFolder()
{
    m_dir->createFile(QStringLiteral("sub/deep/x.txt"));
    QVERIFY(showMainWindow());
    Orcinus::WindowContext *context = plugins()->context();
    DolphinView *view = m_mainWindow->activeViewContainer()->view();
    view->setViewMode(DolphinView::IconsView);
    const QUrl a = QUrl::fromLocalFile(m_dir->path() + QStringLiteral("/a.txt"));
    const QUrl b = QUrl::fromLocalFile(m_dir->path() + QStringLiteral("/b.txt"));
    const QUrl inner = QUrl::fromLocalFile(m_dir->path() + QStringLiteral("/sub/inner.txt"));

    context->revealItems({inner, a});
    QTRY_COMPARE(view->selectedItems().urlList(), QList<QUrl>({inner}));
    QCOMPARE(context->url().adjusted(QUrl::StripTrailingSlash), QUrl::fromLocalFile(m_dir->path() + QStringLiteral("/sub")));
    // Not below the shown folder.
    view->setViewMode(DolphinView::DetailsView);
    context->revealItems({a, b});
    QTRY_COMPARE(view->selectedItems().count(), 2);
    QCOMPARE(view->currentItemUrl(), a);
    QCOMPARE(context->url().adjusted(QUrl::StripTrailingSlash), m_dir->url().adjusted(QUrl::StripTrailingSlash));
}

// A plugin goes up to a folder above and reveals there at once, before the folder is listed.
void WhaleWindowPluginsTest::testRevealAfterOpenUrl()
{
    m_dir->createFile(QStringLiteral("sub/deep/x.txt"));
    m_dir->createFile(QStringLiteral("sub/other/y.txt"));
    QVERIFY(showMainWindow());
    Orcinus::WindowContext *context = plugins()->context();
    DolphinView *view = m_mainWindow->activeViewContainer()->view();
    view->setViewMode(DolphinView::DetailsView);
    const QUrl y = QUrl::fromLocalFile(m_dir->path() + QStringLiteral("/sub/other/y.txt"));
    const QUrl x = QUrl::fromLocalFile(m_dir->path() + QStringLiteral("/sub/deep/x.txt"));

    context->openUrl(QUrl::fromLocalFile(m_dir->path() + QStringLiteral("/sub/other")));
    QTRY_COMPARE(view->url().adjusted(QUrl::StripTrailingSlash), QUrl::fromLocalFile(m_dir->path() + QStringLiteral("/sub/other")));
    QTRY_VERIFY(view->showsItem(y));
    context->openUrl(m_dir->url());
    context->revealItems({x});
    QTRY_COMPARE(view->selectedItems().urlList(), QList<QUrl>({x}));
    QCOMPARE(context->url().adjusted(QUrl::StripTrailingSlash), m_dir->url().adjusted(QUrl::StripTrailingSlash));
    // The view does not select the folder it came from afterwards.
    QTest::qWait(200);
    QCOMPARE(view->selectedItems().urlList(), QList<QUrl>({x}));
}

void WhaleWindowPluginsTest::testRevealLeavesTheUsersSelection()
{
    m_dir->createFile(QStringLiteral("sub/deep/x.txt"));
    QVERIFY(showMainWindow());
    Orcinus::WindowContext *context = plugins()->context();
    DolphinView *view = m_mainWindow->activeViewContainer()->view();
    view->setViewMode(DolphinView::DetailsView);
    const QUrl x = QUrl::fromLocalFile(m_dir->path() + QStringLiteral("/sub/deep/x.txt"));
    const QUrl b = QUrl::fromLocalFile(m_dir->path() + QStringLiteral("/b.txt"));
    context->revealItems({x});
    context->selectItems({b}); // before the folders are listed
    QTRY_VERIFY(view->showsItem(x));
    QTest::qWait(50);
    QCOMPARE(view->selectedItems().urlList(), QList<QUrl>({b}));
}

void WhaleWindowPluginsTest::testOpenUrlTargets()
{
    QVERIFY(showMainWindow());
    Orcinus::WindowContext *context = plugins()->context();
    const QUrl sub = QUrl::fromLocalFile(m_dir->path() + QStringLiteral("/sub"));

    context->openUrl(sub, Orcinus::WindowContext::OpenTarget::NewTab);
    QTRY_COMPARE(m_mainWindow->m_tabWidget->count(), 2);
    QCOMPARE(m_mainWindow->m_tabWidget->currentIndex(), 1);
    QTRY_COMPARE(context->url(), sub);

    m_mainWindow->m_tabWidget->setCurrentIndex(0);
    QTRY_COMPARE(context->url(), m_dir->url());
    context->openUrl(sub, Orcinus::WindowContext::OpenTarget::OtherView);
    DolphinTabPage *tabPage = m_mainWindow->m_tabWidget->currentTabPage();
    QTRY_VERIFY(tabPage->splitViewEnabled());
    QTRY_COMPARE(tabPage->inactiveViewContainer()->url(), sub);
    QCOMPARE(context->url(), m_dir->url());

    context->openUrl(m_dir->url(), Orcinus::WindowContext::OpenTarget::OtherView);
    QTRY_COMPARE(tabPage->inactiveViewContainer()->url(), m_dir->url());
}

void WhaleWindowPluginsTest::testClosingTheWindowWithAShownPanel()
{
    QVERIFY(showMainWindow());
    dock()->show();
    QTRY_VERIFY(extension()->findChild<QObject *>(QStringLiteral("orcinusTestPanel")));
    QPointer<QWidget> label = dock()->widget();
    QPointer<QObject> ext = extension();
    m_mainWindow.reset();
    QVERIFY(!label);
    QVERIFY(!ext);
}

void WhaleWindowPluginsTest::testProfilesShowAndHideThePanel()
{
    QVERIFY(showMainWindow());
    const WhaleStyleElement *panels = WhaleStyleElements::self().element(QStringLiteral("panels"));
    QVERIFY(panels);
    const QString name = QStringLiteral("plugin:%1/testpanel").arg(testId);
    dock()->setWindowTitle(QStringLiteral("&Test Panel")); // as KAcceleratorManager does

    // Saved with the panel shown, applied with it hidden: shown again.
    dock()->show();
    QTRY_VERIFY(dock()->isVisible());
    const QString shown = panels->capture(m_mainWindow.data());
    QVERIFY2(shown.contains(name + QStringLiteral("=true")), qPrintable(shown));
    QVERIFY2(panels->describe(shown).contains(QStringLiteral("Test Panel")), qPrintable(panels->describe(shown)));
    QVERIFY(!panels->describe(shown).contains(u'&'));
    dock()->hide();
    QVERIFY(panels->capture(m_mainWindow.data()).contains(name + QStringLiteral("=false")));
    panels->apply(m_mainWindow.data(), shown);
    QTRY_VERIFY(dock()->isVisible());

    // A profile from before the panel hides it, as it does with Orcinus' own panels.
    panels->apply(m_mainWindow.data(), QStringLiteral("places=false,folders=false,information=false,terminal=false"));
    QTRY_VERIFY(!dock()->isVisible());

    // Panels of plugins that are missing are skipped, and named by their plugin.
    const QString missing = QStringLiteral("plugin:orcinus_missing/panel=true");
    panels->apply(m_mainWindow.data(), missing);
    QVERIFY(!dock()->isVisible());
    QVERIFY2(panels->describe(missing).contains(QStringLiteral("orcinus_missing")), qPrintable(panels->describe(missing)));
}

void WhaleWindowPluginsTest::testTheAgentSeesAndSizesThePanel()
{
    QVERIFY(showMainWindow());
    const QList<WhaleAiWindowTool> tools = WhaleAiWindowTools::create(m_mainWindow.data());
    const auto call = [&tools](const QString &name, const QJsonObject &arguments, bool *error) {
        for (const WhaleAiWindowTool &tool : tools) {
            if (tool.name == name) {
                QString notice;
                return tool.call(arguments, error, &notice);
            }
        }
        *error = true;
        return QJsonObject();
    };
    const QString id = QStringLiteral("plugin:%1/testpanel").arg(testId);
    const auto entry = [&call, &id]() {
        bool error = false;
        const QJsonArray panels = call(QStringLiteral("get_window_state"), {}, &error).value(QLatin1String("panels")).toArray();
        for (const QJsonValue &panel : panels) {
            if (panel.toObject().value(QLatin1String("id")).toString() == id) {
                return panel.toObject();
            }
        }
        return QJsonObject();
    };
    QCOMPARE(entry().value(QLatin1String("title")).toString(), QStringLiteral("Test Panel"));
    QCOMPARE(entry().value(QLatin1String("visible")).toBool(), false);

    dock()->setFloating(true); // a floating dock takes its width as it is
    dock()->show();
    QTRY_VERIFY(dock()->isVisible());
    QVERIFY(entry().value(QLatin1String("visible")).toBool());
    bool error = false;
    call(QStringLiteral("set_panel_width"), {{QStringLiteral("panel"), id}, {QStringLiteral("width"), 321}}, &error);
    QVERIFY(!error);
    QTRY_COMPARE(dock()->width(), 321);

    call(QStringLiteral("set_panel_width"), {{QStringLiteral("panel"), QStringLiteral("plugin:nothing/here")}, {QStringLiteral("width"), 321}}, &error);
    QVERIFY(error);
}

void WhaleWindowPluginsTest::testPluginSettings()
{
    qApp->setProperty("orcinusTestPluginSettings", QVariant());
    QVERIFY(showMainWindow());
    dock()->setWindowTitle(QStringLiteral("&Test Panel")); // as KAcceleratorManager does
    m_mainWindow->actionCollection()->action(QStringLiteral("options_configure"))->trigger();
    auto *settings = m_mainWindow->findChild<DolphinSettingsDialog *>();
    QVERIFY(settings);
    auto *page = settings->findChild<WhalePluginsSettingsPage *>();
    const auto box = [page]() {
        return page->findChild<QCheckBox *>(QStringLiteral("orcinusTestPluginSettings_box"));
    };
    QVERIFY(!box()); // only when the user looks at it
    Q_EMIT settings->findChild<PanelSettingsPage *>()->pluginSettingsRequested(testId);
    QTRY_VERIFY(box() && box()->isVisible());
    auto *list = page->findChild<QListWidget *>(QStringLiteral("pluginList"));
    QCOMPARE(list->currentItem()->data(Qt::UserRole).toString(), testId);
    QPushButton *apply = settings->findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Apply);
    QVERIFY(box()->isChecked());
    QVERIFY(!apply->isEnabled());
    if (const QString file = qEnvironmentVariable("WHALE_TEST_SCREENSHOT"); !file.isEmpty()) {
        page->setCurrentPlugin(qEnvironmentVariable("WHALE_TEST_SCREENSHOT_PLUGIN", testId));
        QCoreApplication::processEvents();
        QVERIFY(settings->grab().save(file));
        page->setCurrentPlugin(testId);
    }

    // The buttons of the settings dialog are for the plugin as well.
    box()->click();
    QVERIFY(apply->isEnabled());
    QVERIFY(!qApp->property("orcinusTestPluginSettings").isValid());
    apply->click();
    QCOMPARE(qApp->property("orcinusTestPluginSettings").toBool(), false);
    QVERIFY(qApp->property("orcinusTestPluginSettings").isValid());
    QVERIFY(!apply->isEnabled());
    page->restoreDefaults();
    QVERIFY(box()->isChecked());
    QVERIFY(apply->isEnabled());
    QCOMPARE(qApp->property("orcinusTestPluginSettings").toBool(), false); // not applied yet
    apply->click();
    QCOMPARE(qApp->property("orcinusTestPluginSettings").toBool(), true);

    // Settings of a plugin that is being disabled cannot be changed.
    list->currentItem()->setCheckState(Qt::Unchecked);
    QVERIFY(!box()->isEnabled());
    list->currentItem()->setCheckState(Qt::Checked);
    QVERIFY(box()->isEnabled());

    // The link to the settings of its panel, without the shortcut in the title.
    // Other installed plugins may have links as well.
    const auto links = page->findChildren<QLabel *>(QStringLiteral("panelLink"));
    const auto visible = std::find_if(links.cbegin(), links.cend(), [](const QLabel *label) {
        return label->isVisible();
    });
    QVERIFY(visible != links.cend());
    QLabel *link = *visible;
    QVERIFY(link->text().contains(QStringLiteral("“Test Panel”")));
    Q_EMIT link->linkActivated(QString());
    QTRY_VERIFY(settings->findChild<PanelSettingsPage *>()->isVisible());
    QCOMPARE(settings->findChild<QListWidget *>(QStringLiteral("panelList"))->currentItem()->text(), QStringLiteral("Test Panel"));
}

void WhaleWindowPluginsTest::testPanelSettings()
{
    qApp->setProperty("orcinusTestPanelSettings", QVariant());
    QVERIFY(showMainWindow());
    QVERIFY(!dock()->isVisible()); // not created yet
    qobject_cast<DolphinDockWidget *>(dock())->configureAction()->trigger();
    auto *settings = m_mainWindow->findChild<DolphinSettingsDialog *>();
    QVERIFY(settings);
    auto *box = settings->findChild<QCheckBox *>(QStringLiteral("orcinusTestPanelSettings_box"));
    QVERIFY(box);
    QTRY_VERIFY(box->isVisible());
    QPushButton *apply = settings->findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Apply);
    QVERIFY(apply && !apply->isEnabled());
    box->click();
    QVERIFY(apply->isEnabled());
    apply->click();
    QCOMPARE(qApp->property("orcinusTestPanelSettings").toBool(), false);
    settings->findChild<PanelSettingsPage *>()->restoreDefaults();
    QVERIFY(box->isChecked());

    // The link to the settings of the plugin.
    const auto links = settings->findChildren<QLabel *>(QStringLiteral("pluginLink"));
    const auto link = std::find_if(links.cbegin(), links.cend(), [](const QLabel *label) {
        return label->isVisible();
    });
    QVERIFY(link != links.cend());
    QLabel *label = *link;
    Q_EMIT label->linkActivated(QString());
    QTRY_VERIFY(settings->findChild<QCheckBox *>(QStringLiteral("orcinusTestPluginSettings_box")));
    QTRY_VERIFY(settings->findChild<QCheckBox *>(QStringLiteral("orcinusTestPluginSettings_box"))->isVisible());
}

void WhaleWindowPluginsTest::testAiToolsOfThePlugin()
{
    QVERIFY(showMainWindow());
    using Permission = Orcinus::AiToolInfo::Permission;
    auto toolsByName = [this] {
        QHash<QString, WhaleAiPluginTool> result;
        const QList<WhaleAiPluginTool> tools = plugins()->aiTools();
        for (const WhaleAiPluginTool &tool : tools) {
            if (tool.name.startsWith(testId + QStringLiteral("__"))) {
                result.insert(tool.name, tool);
            }
        }
        return result;
    };
    QHash<QString, WhaleAiPluginTool> tools = toolsByName();
    // "Bad-Id" is left out, "upload" is not there yet.
    QCOMPARE(tools.size(), 2);
    const WhaleAiPluginTool echo = tools.value(QStringLiteral("orcinus_testwindow__echo"));
    const WhaleAiPluginTool remember = tools.value(QStringLiteral("orcinus_testwindow__remember"));
    QCOMPARE(echo.pluginName, QStringLiteral("Test Window Plugin (orcinus_testwindow)"));
    QCOMPARE(echo.permission, Permission::Allowed);
    QCOMPARE(remember.permission, Permission::Ask);

    // The extension changes its tools.
    QSignalSpy changed(plugins(), &WhaleWindowPlugins::aiToolsChanged);
    QVERIFY(QMetaObject::invokeMethod(extension(), "setUploadTool", Q_ARG(bool, true)));
    QCOMPARE(changed.size(), 1);
    tools = toolsByName();
    QCOMPARE(tools.size(), 3);
    QCOMPARE(tools.value(QStringLiteral("orcinus_testwindow__upload")).permission, Permission::Denied);

    // A call reaches the extension, which sees the window.
    Orcinus::AiToolCall call(QStringLiteral("echo"), {{QStringLiteral("text"), QStringLiteral("hi")}});
    QSignalSpy done(&call, &Orcinus::AiToolCall::done);
    QVERIFY(echo.start(&call));
    QCOMPARE(done.size(), 1);
    const QJsonObject result = done.first().at(0).toJsonObject();
    QCOMPARE(result.value(QLatin1String("text")).toString(), QStringLiteral("hi"));
    QCOMPARE(result.value(QLatin1String("folder")).toString(), m_dir->url().toString());

    // One that answers later.
    Orcinus::AiToolCall later(QStringLiteral("remember"), {{QStringLiteral("text"), QStringLiteral("note")}});
    QSignalSpy laterDone(&later, &Orcinus::AiToolCall::done);
    QVERIFY(remember.start(&later));
    QCOMPARE(laterDone.size(), 0);
    QTRY_COMPARE(laterDone.size(), 1);
    QCOMPARE(laterDone.first().at(2).toString(), QStringLiteral("Remembered: note"));
    QCOMPARE(extension()->property("remembered").toString(), QStringLiteral("note"));

    // After the window is gone, the tool says so instead of crashing.
    m_mainWindow.reset();
    Orcinus::AiToolCall orphan(QStringLiteral("echo"), {{QStringLiteral("text"), QStringLiteral("hi")}});
    QVERIFY(!echo.start(&orphan));
}

void WhaleWindowPluginsTest::testAiToolNames()
{
    QCOMPARE(WhaleWindowPlugins::aiToolName(QStringLiteral("orcinus_git"), QStringLiteral("status")), QStringLiteral("orcinus_git__status"));
    QCOMPARE(WhaleWindowPlugins::aiToolName(QStringLiteral("My-Plugin.x"), QStringLiteral("go")), QStringLiteral("my_plugin_x__go"));
    QVERIFY(WhaleWindowPlugins::isValidAiToolId(QStringLiteral("status")));
    QVERIFY(WhaleWindowPlugins::isValidAiToolId(QStringLiteral("lfs_track2")));
    QVERIFY(!WhaleWindowPlugins::isValidAiToolId(QStringLiteral("Bad-Id")));
    QVERIFY(!WhaleWindowPlugins::isValidAiToolId(QStringLiteral("_hidden")));
    QVERIFY(!WhaleWindowPlugins::isValidAiToolId(QStringLiteral("a__b")));
    QVERIFY(!WhaleWindowPlugins::isValidAiToolId(QString(41, QLatin1Char('a'))));
    QVERIFY(!WhaleWindowPlugins::isValidAiToolId(QString()));
}

void WhaleWindowPluginsTest::testAiToolsSettings()
{
    using Permission = Orcinus::AiToolInfo::Permission;
    KConfigGroup(KSharedConfig::openConfig(), QStringLiteral("AiToolPermissions")).deleteGroup();
    QVERIFY(showMainWindow());
    m_mainWindow->actionCollection()->action(QStringLiteral("options_configure"))->trigger();
    auto *settings = m_mainWindow->findChild<DolphinSettingsDialog *>();
    QVERIFY(settings);
    auto *page = settings->findChild<WhalePluginsSettingsPage *>();
    Q_EMIT settings->findChild<PanelSettingsPage *>()->pluginSettingsRequested(testId);
    QTabWidget *tabs = nullptr;
    // The installed plugins have tabs too (e.g. orcinus-git): the ones shown.
    QTRY_VERIFY([&]() {
        const auto all = page->findChildren<QTabWidget *>(QStringLiteral("pluginTabs"));
        const auto shown = std::find_if(all.cbegin(), all.cend(), [](const QTabWidget *widget) {
            return widget->isVisible();
        });
        tabs = shown == all.cend() ? nullptr : *shown;
        return tabs != nullptr;
    }());

    // The plugin's pages in its order (one named by Orcinus), "AI Tools" last.
    QCOMPARE(tabs->count(), 3);
    QCOMPARE(tabs->tabText(0), QStringLiteral("General"));
    QCOMPARE(tabs->tabText(1), QStringLiteral("Settings"));
    QCOMPARE(tabs->tabText(2), QStringLiteral("AI Tools"));
    tabs->setCurrentIndex(2);
    QWidget *aiPage = tabs->widget(2);
    auto combo = [aiPage](const QString &name) {
        return aiPage->findChild<QComboBox *>(name);
    };
    // "Bad-Id" is not there; the reading tool may be used, the changing one asks.
    QVERIFY(combo(QStringLiteral("aiTool_echo")));
    QVERIFY(combo(QStringLiteral("aiTool_remember")));
    QVERIFY(!combo(QStringLiteral("aiTool_Bad-Id")));
    QVERIFY(!combo(QStringLiteral("aiToolsGroup_remote")));
    QCOMPARE(combo(QStringLiteral("aiTool_echo"))->currentData().toInt(), int(Permission::Allowed));
    QCOMPARE(combo(QStringLiteral("aiTool_remember"))->currentData().toInt(), int(Permission::Ask));
    QCOMPARE(combo(QStringLiteral("aiToolsGroup_read"))->currentData().toInt(), int(Permission::Allowed));
    // Different: "Mixed".
    QCOMPARE(combo(QStringLiteral("aiToolsAll"))->currentIndex(), -1);
    QCOMPARE(combo(QStringLiteral("aiToolsAll"))->currentText(), QString());
    QCOMPARE(combo(QStringLiteral("aiToolsAll"))->placeholderText(), QStringLiteral("Mixed"));
    if (const QString file = qEnvironmentVariable("WHALE_TEST_SCREENSHOT_AI"); !file.isEmpty()) {
        QCoreApplication::processEvents();
        QVERIFY(settings->grab().save(file));
    }

    // A group sets its tools; "all" follows.
    QPushButton *apply = settings->findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Apply);
    QVERIFY(!apply->isEnabled());
    QComboBox *local = combo(QStringLiteral("aiToolsGroup_local"));
    local->setCurrentIndex(local->findData(int(Permission::Allowed)));
    Q_EMIT local->activated(local->currentIndex());
    QCOMPARE(combo(QStringLiteral("aiTool_remember"))->currentData().toInt(), int(Permission::Allowed));
    QCOMPARE(combo(QStringLiteral("aiToolsAll"))->currentData().toInt(), int(Permission::Allowed));
    QVERIFY(apply->isEnabled());

    // Saved with Apply; the window offers the tools with the new permission.
    QSignalSpy changed(plugins(), &WhaleWindowPlugins::aiToolsChanged);
    apply->click();
    QCOMPARE(changed.size(), 1);
    const QList<WhaleAiPluginTool> tools = plugins()->aiTools();
    const auto remember = std::find_if(tools.cbegin(), tools.cend(), [](const WhaleAiPluginTool &tool) {
        return tool.name == QLatin1String("orcinus_testwindow__remember");
    });
    QVERIFY(remember != tools.cend());
    QCOMPARE(remember->permission, Permission::Allowed);

    // "All" to "Do not use", then the defaults again.
    QComboBox *all = combo(QStringLiteral("aiToolsAll"));
    all->setCurrentIndex(all->findData(int(Permission::Denied)));
    Q_EMIT all->activated(all->currentIndex());
    QCOMPARE(combo(QStringLiteral("aiTool_echo"))->currentData().toInt(), int(Permission::Denied));
    page->restoreDefaults();
    QCOMPARE(combo(QStringLiteral("aiTool_echo"))->currentData().toInt(), int(Permission::Allowed));
    QCOMPARE(combo(QStringLiteral("aiTool_remember"))->currentData().toInt(), int(Permission::Ask));
    apply->click();
    QCOMPARE(WhaleAiToolPermissions::permission(testId, Orcinus::AiToolInfo(QStringLiteral("remember"), {}, {}, Orcinus::AiToolInfo::Kind::LocalChange)),
             Permission::Ask);
    // The defaults are not written down.
    QVERIFY(KConfigGroup(KSharedConfig::openConfig(), QStringLiteral("AiToolPermissions")).keyList().isEmpty());

    // Disabled with the plugin.
    auto *list = page->findChild<QListWidget *>(QStringLiteral("pluginList"));
    list->currentItem()->setCheckState(Qt::Unchecked);
    QVERIFY(!tabs->isEnabled());
    list->currentItem()->setCheckState(Qt::Checked);
}

void WhaleWindowPluginsTest::testAskAi()
{
    QVERIFY(showMainWindow());
    Orcinus::WindowContext *context = plugins()->context();
    QVERIFY(context->isAiAvailable());
    QDockWidget *aiDock = m_mainWindow->findChild<QDockWidget *>(QStringLiteral("aiDock"));
    QVERIFY(aiDock);
    QVERIFY(!aiDock->isVisible());
    auto *input = aiDock->findChild<QPlainTextEdit *>(QStringLiteral("input"));
    QVERIFY(input);

    // Shown, the text put in, nothing sent.
    context->askAi(QStringLiteral("Suggest a commit message."));
    QTRY_VERIFY(aiDock->isVisible());
    QCOMPARE(input->toPlainText(), QStringLiteral("Suggest a commit message."));
    QVERIFY(m_mainWindow->actionCollection()->action(QStringLiteral("show_ai_panel"))->isChecked());

    // What the user typed stays; the request comes after it.
    input->setPlainText(QStringLiteral("Be brief."));
    context->askAi(QStringLiteral("Suggest a commit message."));
    QCOMPARE(input->toPlainText(), QStringLiteral("Be brief.\n\nSuggest a commit message."));
    context->askAi(QStringLiteral("   "));
    QCOMPARE(input->toPlainText(), QStringLiteral("Be brief.\n\nSuggest a commit message."));
}

void WhaleWindowPluginsTest::testClosingTheWindowWithOpenSettings()
{
    QVERIFY(showMainWindow());
    qobject_cast<DolphinDockWidget *>(dock())->configureAction()->trigger();
    QPointer<QCheckBox> box = m_mainWindow->findChild<QCheckBox *>(QStringLiteral("orcinusTestPanelSettings_box"));
    QVERIFY(box);
    m_mainWindow.reset();
    QVERIFY(!box);
}

QTEST_MAIN(WhaleWindowPluginsTest)

#include "whalewindowpluginstest.moc"
