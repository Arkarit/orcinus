/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "config-dolphin.h"
#include "dolphin_generalsettings.h"
#include "dolphindockwidget.h"
#include "dolphinmainwindow.h"
#include "testdir.h"
#include "testhelpers.h"

#include <KActionCollection>
#include <KActionMenu>
#include <KLocalizedString>

#include <QMenu>
#include <QStandardPaths>
#include <QTest>

/**
 * The positions of the panels without dragging them: left, right, bottom, detached (#10).
 */
class WhalePanelPositionTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void init();
    void cleanup();

    void testSides();
    void testMenu();
    void testDetachAndDock();
    void testDetachedWhileLocked();
    void testHiddenPanelStaysHidden();
    void testButtonDocksAgain();
    void testSavedState();
    void testShortcutWhileDetached();
    void testCloseWindowWhileDetached();
    void testMenuOfAllPanels();

private:
    DolphinDockWidget *dock(const char *name) const;
    void setLocked(bool locked);
    static QStringList names(const QMenu &menu);
    static QAction *checked(const QMenu &menu);

    QTemporaryDir m_tmpHome;
    QScopedPointer<TestDir> m_dir;
    QScopedPointer<DolphinMainWindow> m_mainWindow;
};

void WhalePanelPositionTest::initTestCase()
{
    QVERIFY(m_tmpHome.isValid());
    QCoreApplication::setApplicationName(QStringLiteral(WHALE_COMPONENT));
    QCoreApplication::setOrganizationDomain(QStringLiteral(WHALE_ORG_DOMAIN));
    qputenv("HOME", m_tmpHome.path().toUtf8());
    qputenv("XDG_DATA_HOME", m_tmpHome.filePath(QStringLiteral("data")).toUtf8());
    QStandardPaths::setTestModeEnabled(true);
    TestHelpers::disableAnimations();
    TestHelpers::openNewWindowsInSingleView();
    KLocalizedString::setApplicationDomain(TRANSLATION_DOMAIN);
    GeneralSettings::self()->setRememberOpenedTabs(false);
}

void WhalePanelPositionTest::init()
{
    m_dir.reset(new TestDir());
    m_mainWindow.reset(new DolphinMainWindow());
    m_mainWindow->setAutoSaveSettings(QStringLiteral("PanelPositionTest"), false);
    m_mainWindow->openDirectories({m_dir->url()}, false);
    m_mainWindow->resize(1200, 800);
    m_mainWindow->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
    setLocked(true); // the default
    for (const char *name : {"placesDock", "foldersDock", "infoDock", "aiDock"}) {
        if (DolphinDockWidget *panel = dock(name)) {
            panel->setVisible(qstrcmp(name, "foldersDock") == 0);
        }
    }
    QTRY_VERIFY(dock("foldersDock")->isVisible());
    // The window remembers where the test before left it.
    dock("foldersDock")->dockAt(Qt::LeftDockWidgetArea);
}

void WhalePanelPositionTest::cleanup()
{
    m_mainWindow.reset();
    m_dir.reset();
}

DolphinDockWidget *WhalePanelPositionTest::dock(const char *name) const
{
    return m_mainWindow->findChild<DolphinDockWidget *>(QLatin1String(name));
}

void WhalePanelPositionTest::setLocked(bool locked)
{
    if (GeneralSettings::lockPanels() != locked) {
        m_mainWindow->actionCollection()->action(QStringLiteral("lock_panels"))->trigger();
    }
    QCOMPARE(dock("foldersDock")->isLocked(), locked);
}

QStringList WhalePanelPositionTest::names(const QMenu &menu)
{
    QStringList result;
    const QList<QAction *> actions = menu.actions();
    for (const QAction *action : actions) {
        result.append(action->objectName());
    }
    return result;
}

QAction *WhalePanelPositionTest::checked(const QMenu &menu)
{
    const QList<QAction *> actions = menu.actions();
    const auto it = std::find_if(actions.cbegin(), actions.cend(), [](const QAction *action) {
        return action->isChecked();
    });
    return it == actions.cend() ? nullptr : *it;
}

void WhalePanelPositionTest::testSides()
{
    DolphinDockWidget *folders = dock("foldersDock");
    m_mainWindow->resizeDocks({folders}, {260}, Qt::Horizontal);
    QTRY_COMPARE(folders->width(), 260);
    folders->dockAt(Qt::RightDockWidgetArea); // with locked panels
    QCOMPARE(m_mainWindow->dockWidgetArea(folders), Qt::RightDockWidgetArea);
    QVERIFY(folders->isVisible());
    QTRY_COMPARE(folders->width(), 260);
    QVERIFY(folders->x() > m_mainWindow->centralWidget()->x());
    folders->dockAt(Qt::BottomDockWidgetArea); // not allowed for this one
    QCOMPARE(m_mainWindow->dockWidgetArea(folders), Qt::RightDockWidgetArea);
    folders->dockAt(Qt::LeftDockWidgetArea);
    QCOMPARE(m_mainWindow->dockWidgetArea(folders), Qt::LeftDockWidgetArea);
}

void WhalePanelPositionTest::testMenu()
{
    DolphinDockWidget *folders = dock("foldersDock");
    QMenu *menu = folders->positionAction()->menu();
    QVERIFY(menu);
    for (int i = 0; i < 2; ++i) { // filled anew each time
        Q_EMIT menu->aboutToShow();
        QCOMPARE(names(*menu), QStringList({QStringLiteral("position_left"), QStringLiteral("position_right"), QStringLiteral("position_detached")}));
    }
    QCOMPARE(checked(*menu)->objectName(), QStringLiteral("position_left"));
    menu->findChild<QAction *>(QStringLiteral("position_right"))->trigger();
    QCOMPARE(m_mainWindow->dockWidgetArea(folders), Qt::RightDockWidgetArea);
    Q_EMIT menu->aboutToShow();
    QCOMPARE(checked(*menu)->objectName(), QStringLiteral("position_right"));
    menu->findChild<QAction *>(QStringLiteral("position_detached"))->trigger();
    QVERIFY(folders->isFloating());
    Q_EMIT menu->aboutToShow();
    QCOMPARE(checked(*menu)->objectName(), QStringLiteral("position_detached"));

    if (DolphinDockWidget *ai = dock("aiDock")) {
        QMenu all;
        ai->addPositionActions(&all);
        QVERIFY(names(all).contains(QLatin1String("position_bottom")));
    }
}

void WhalePanelPositionTest::testDetachAndDock()
{
    DolphinDockWidget *folders = dock("foldersDock");
    folders->detach();
    QVERIFY(folders->isFloating() && folders->isWindow() && folders->isVisible());
    QVERIFY(folders->width() >= 240 && folders->height() >= 240);
    folders->detach(); // again: nothing
    QVERIFY(folders->isFloating());
    // To the other side than before.
    folders->dockAt(Qt::RightDockWidgetArea);
    QVERIFY(!folders->isFloating() && folders->isVisible());
    QCOMPARE(m_mainWindow->dockWidgetArea(folders), Qt::RightDockWidgetArea);
    // And to the same one.
    folders->detach();
    folders->dockAt(Qt::RightDockWidgetArea);
    QVERIFY(!folders->isFloating());
    QCOMPARE(m_mainWindow->dockWidgetArea(folders), Qt::RightDockWidgetArea);
}

void WhalePanelPositionTest::testDetachedWhileLocked()
{
    // https://bugs.kde.org/show_bug.cgi?id=288629: a detached panel without a title bar could
    // neither be moved nor closed.
    DolphinDockWidget *folders = dock("foldersDock");
    QVERIFY(folders->titleBarWidget());
    folders->detach();
    QCoreApplication::processEvents();
    QVERIFY(!folders->titleBarWidget());
    QVERIFY(folders->features().testFlag(QDockWidget::DockWidgetClosable) && folders->features().testFlag(QDockWidget::DockWidgetMovable));
    setLocked(false);
    QVERIFY(!folders->titleBarWidget());
    setLocked(true);
    QVERIFY(!folders->titleBarWidget());
    folders->dockAt(Qt::LeftDockWidgetArea);
    QCoreApplication::processEvents();
    QVERIFY(folders->titleBarWidget());
    QVERIFY(!folders->features().testFlag(QDockWidget::DockWidgetMovable));
    // Docked and unlocked, dragging does not detach it.
    setLocked(false);
    QVERIFY(!folders->titleBarWidget());
    QVERIFY(!folders->features().testFlag(QDockWidget::DockWidgetFloatable));
}

void WhalePanelPositionTest::testHiddenPanelStaysHidden()
{
    DolphinDockWidget *info = dock("infoDock");
    QVERIFY(info->isHidden());
    info->dockAt(Qt::LeftDockWidgetArea);
    QVERIFY(info->isHidden());
    QCOMPARE(m_mainWindow->dockWidgetArea(info), Qt::LeftDockWidgetArea);
    info->detach();
    QVERIFY(info->isHidden() && info->isFloating());
    info->toggleViewAction()->trigger();
    QVERIFY(info->isVisible() && info->isFloating());
    info->close();
    QVERIFY(info->isHidden() && !info->toggleViewAction()->isChecked());
}

void WhalePanelPositionTest::testButtonDocksAgain()
{
    DolphinDockWidget *folders = dock("foldersDock");
    folders->detach();
    folders->setFloating(false); // as the button in the title bar does
    QTRY_VERIFY(folders->titleBarWidget());
    QCOMPARE(m_mainWindow->dockWidgetArea(folders), Qt::LeftDockWidgetArea);
}

void WhalePanelPositionTest::testSavedState()
{
    dock("foldersDock")->detach();
    dock("foldersDock")->resize(333, 444);
    const QByteArray state = m_mainWindow->saveState();
    QScopedPointer<DolphinMainWindow> other(new DolphinMainWindow());
    other->openDirectories({m_dir->url()}, false);
    other->show();
    QVERIFY(QTest::qWaitForWindowExposed(other.data()));
    QVERIFY(other->restoreState(state));
    auto *folders = other->findChild<DolphinDockWidget *>(QStringLiteral("foldersDock"));
    QVERIFY(folders->isFloating() && folders->isVisible());
    QTRY_VERIFY(!folders->titleBarWidget()); // usable, although the panels are locked
    QCOMPARE(folders->size(), QSize(333, 444));
}

void WhalePanelPositionTest::testShortcutWhileDetached()
{
    // The shortcuts of the window work in a detached panel as well.
    DolphinDockWidget *folders = dock("foldersDock");
    folders->detach();
    folders->activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(folders));
    QVERIFY(dock("infoDock")->isHidden());
    QTest::keyClick(folders, Qt::Key_F11);
    QTRY_VERIFY(dock("infoDock")->isVisible());
}

void WhalePanelPositionTest::testCloseWindowWhileDetached()
{
    const QPointer<DolphinDockWidget> folders = dock("foldersDock");
    folders->detach();
    QVERIFY(folders->isVisible());
    m_mainWindow.reset();
    QVERIFY(!folders);
}

void WhalePanelPositionTest::testMenuOfAllPanels()
{
    auto *positions = qobject_cast<KActionMenu *>(m_mainWindow->actionCollection()->action(QStringLiteral("position_panels")));
    QVERIFY(positions);
    Q_EMIT positions->menu()->aboutToShow();
    // Only the visible ones.
    const QList<QMenu *> menus = positions->menu()->findChildren<QMenu *>(Qt::FindDirectChildrenOnly);
    QVERIFY(std::any_of(menus.cbegin(), menus.cend(), [this](const QMenu *menu) {
        return menu->title() == dock("foldersDock")->windowTitle();
    }));
    QVERIFY(std::none_of(menus.cbegin(), menus.cend(), [this](const QMenu *menu) {
        return menu->title() == dock("infoDock")->windowTitle();
    }));
    auto *panels = qobject_cast<KActionMenu *>(m_mainWindow->actionCollection()->action(QStringLiteral("panels")));
    QVERIFY(panels->menu()->actions().contains(positions));
}

QTEST_MAIN(WhalePanelPositionTest)

#include "whalepanelpositiontest.moc"
