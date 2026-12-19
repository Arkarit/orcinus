/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "config-dolphin.h"
#include "dolphin_folderspanelsettings.h"
#include "dolphin_generalsettings.h"
#include "dolphindockwidget.h"
#include "dolphinmainwindow.h"
#include "settings/dolphinsettingsdialog.h"
#include "settings/interface/panelsettingspage.h"
#include "testdir.h"
#include "testhelpers.h"
#if HAVE_AI_CANVAS
#include "whaleaicanvassettings.h"
#endif

#include <KActionCollection>
#include <KLocalizedString>

#include <QCheckBox>
#include <QComboBox>
#include <QContextMenuEvent>
#include <QDialogButtonBox>
#include <QListWidget>
#include <QMenu>
#include <QPushButton>
#include <QStandardPaths>
#include <QTabWidget>
#include <QTest>
#include <QTimer>

/**
 * The page "Panels" of the settings dialog.
 */
class WhalePanelSettingsPageTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void init();
    void cleanup();

    void testListsPanels();
    void testPosition();
    void testCancelKeepsPosition();
    void testFollowsMovedPanel();
    void testDefaults();
    void testFoldersOption();
    void testConfigurePanelOpensPage();
    void testContentsMenu();
    void testCanvasTabs();

private:
    void openDialog(const QString &dockName = QString());
    DolphinDockWidget *dock(const char *name) const;
    QComboBox *position(const char *dockName) const;
    QString currentPanel() const;
    static void choose(QComboBox *box, int area);

    QTemporaryDir m_tmpHome;
    QScopedPointer<TestDir> m_dir;
    QScopedPointer<DolphinMainWindow> m_mainWindow;
    QPointer<DolphinSettingsDialog> m_dialog;
    PanelSettingsPage *m_page = nullptr;
};

void WhalePanelSettingsPageTest::initTestCase()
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

void WhalePanelSettingsPageTest::init()
{
    m_dir.reset(new TestDir());
    m_mainWindow.reset(new DolphinMainWindow());
    m_mainWindow->setAutoSaveSettings(QStringLiteral("PanelSettingsPageTest"), false);
    m_mainWindow->openDirectories({m_dir->url()}, false);
    m_mainWindow->resize(1200, 800);
    m_mainWindow->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.data()));
    dock("foldersDock")->dockAt(Qt::LeftDockWidgetArea);
    dock("foldersDock")->show();
}

void WhalePanelSettingsPageTest::cleanup()
{
    delete m_dialog.data();
    m_page = nullptr;
    m_mainWindow.reset();
    m_dir.reset();
}

void WhalePanelSettingsPageTest::openDialog(const QString &dockName)
{
    QVERIFY(QMetaObject::invokeMethod(m_mainWindow.data(), "editPanelSettings", Q_ARG(QString, dockName)));
    m_dialog = m_mainWindow->findChild<DolphinSettingsDialog *>();
    QVERIFY(m_dialog);
    m_page = m_dialog->findChild<PanelSettingsPage *>();
    QVERIFY(m_page);
    QTRY_VERIFY(m_page->isVisible());
}

DolphinDockWidget *WhalePanelSettingsPageTest::dock(const char *name) const
{
    return m_mainWindow->findChild<DolphinDockWidget *>(QLatin1String(name));
}

QComboBox *WhalePanelSettingsPageTest::position(const char *dockName) const
{
    return m_page->findChild<QComboBox *>(QLatin1String(dockName) + QLatin1String("_position"));
}

QString WhalePanelSettingsPageTest::currentPanel() const
{
    const QListWidgetItem *item = m_page->findChild<QListWidget *>(QStringLiteral("panelList"))->currentItem();
    return item ? item->data(Qt::UserRole).toString() : QString();
}

void WhalePanelSettingsPageTest::choose(QComboBox *box, int area)
{
    QVERIFY(box->findData(area) >= 0);
    box->setCurrentIndex(box->findData(area));
}

void WhalePanelSettingsPageTest::testListsPanels()
{
    openDialog();
    const auto *list = m_page->findChild<QListWidget *>(QStringLiteral("panelList"));
    QCOMPARE(list->item(0)->data(Qt::UserRole).toString(), QStringLiteral("placesDock"));
    QCOMPARE(currentPanel(), QStringLiteral("placesDock"));
    QVERIFY(position("foldersDock"));
    QCOMPARE(position("foldersDock")->findData(int(Qt::BottomDockWidgetArea)), -1); // not allowed
    if (dock("aiDock")) { // hidden, listed all the same
        QVERIFY(dock("aiDock")->isHidden());
        QVERIFY(position("aiDock")->findData(int(Qt::BottomDockWidgetArea)) >= 0);
    }
    QVERIFY(!m_dialog->findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Apply)->isEnabled());
    if (const QString file = qEnvironmentVariable("WHALE_TEST_SCREENSHOT"); !file.isEmpty()) {
        m_page->setCurrentPanel(qEnvironmentVariable("WHALE_TEST_SCREENSHOT_PANEL", QStringLiteral("infoDock")));
        QVERIFY(m_dialog->grab().save(file));
    }
}

void WhalePanelSettingsPageTest::testPosition()
{
    openDialog();
    DolphinDockWidget *folders = dock("foldersDock");
    QPushButton *apply = m_dialog->findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Apply);
    choose(position("foldersDock"), Qt::RightDockWidgetArea);
    QVERIFY(apply->isEnabled());
    QCOMPARE(m_mainWindow->dockWidgetArea(folders), Qt::LeftDockWidgetArea); // not yet
    apply->click();
    QCOMPARE(m_mainWindow->dockWidgetArea(folders), Qt::RightDockWidgetArea);
    choose(position("foldersDock"), Qt::NoDockWidgetArea);
    apply->click();
    QVERIFY(folders->isFloating());
    QCoreApplication::processEvents();
    QCOMPARE(position("foldersDock")->currentData().toInt(), int(Qt::NoDockWidgetArea));
    QVERIFY(!apply->isEnabled());
}

void WhalePanelSettingsPageTest::testCancelKeepsPosition()
{
    openDialog();
    choose(position("foldersDock"), Qt::RightDockWidgetArea);
    m_dialog->reject();
    QCOMPARE(m_mainWindow->dockWidgetArea(dock("foldersDock")), Qt::LeftDockWidgetArea);
}

void WhalePanelSettingsPageTest::testFollowsMovedPanel()
{
    openDialog();
    dock("foldersDock")->dockAt(Qt::RightDockWidgetArea);
    QTRY_COMPARE(position("foldersDock")->currentData().toInt(), int(Qt::RightDockWidgetArea));
    QVERIFY(!m_dialog->findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Apply)->isEnabled());
    // What the user chose stays.
    choose(position("foldersDock"), Qt::LeftDockWidgetArea);
    dock("foldersDock")->detach();
    QCoreApplication::processEvents();
    QCOMPARE(position("foldersDock")->currentData().toInt(), int(Qt::LeftDockWidgetArea));
    m_dialog->findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Apply)->click();
    QVERIFY(!dock("foldersDock")->isFloating());
    QCOMPARE(m_mainWindow->dockWidgetArea(dock("foldersDock")), Qt::LeftDockWidgetArea);
}

void WhalePanelSettingsPageTest::testDefaults()
{
    dock("foldersDock")->dockAt(Qt::RightDockWidgetArea);
    QCOMPARE(dock("foldersDock")->defaultArea(), Qt::LeftDockWidgetArea);
    QCOMPARE(dock("infoDock")->defaultArea(), Qt::RightDockWidgetArea);
    openDialog();
    m_page->restoreDefaults();
    QCOMPARE(position("foldersDock")->currentData().toInt(), int(Qt::LeftDockWidgetArea));
    QCOMPARE(m_mainWindow->dockWidgetArea(dock("foldersDock")), Qt::RightDockWidgetArea); // only with Apply
    m_page->applySettings();
    QCOMPARE(m_mainWindow->dockWidgetArea(dock("foldersDock")), Qt::LeftDockWidgetArea);
}

void WhalePanelSettingsPageTest::testFoldersOption()
{
    const bool before = FoldersPanelSettings::limitFoldersPanelToHome();
    openDialog(QStringLiteral("foldersDock"));
    const QList<QCheckBox *> boxes = m_page->findChildren<QCheckBox *>();
    const auto visible = std::find_if(boxes.cbegin(), boxes.cend(), [](const QCheckBox *box) {
        return box->isVisible();
    });
    QVERIFY(visible != boxes.cend());
    QCOMPARE((*visible)->isChecked(), before);
    (*visible)->click();
    m_page->applySettings();
    QCOMPARE(FoldersPanelSettings::limitFoldersPanelToHome(), !before);
    (*visible)->click();
    m_page->applySettings();
    QCOMPARE(FoldersPanelSettings::limitFoldersPanelToHome(), before);
}

void WhalePanelSettingsPageTest::testConfigurePanelOpensPage()
{
    dock("foldersDock")->configureAction()->trigger();
    m_dialog = m_mainWindow->findChild<DolphinSettingsDialog *>();
    QVERIFY(m_dialog);
    m_page = m_dialog->findChild<PanelSettingsPage *>();
    QTRY_VERIFY(m_page->isVisible());
    QCOMPARE(currentPanel(), QStringLiteral("foldersDock"));
    // The dialog is open already: the same one, at the other panel.
    dock("placesDock")->configureAction()->trigger();
    QCOMPARE(m_mainWindow->findChildren<DolphinSettingsDialog *>().count(), 1);
    QCOMPARE(currentPanel(), QStringLiteral("placesDock"));
    // Without a panel, the page stays where it is.
    m_mainWindow->actionCollection()->action(QStringLiteral("configure_panels"))->trigger();
    QCOMPARE(currentPanel(), QStringLiteral("placesDock"));
}

void WhalePanelSettingsPageTest::testContentsMenu()
{
    const auto menuOpens = [](DolphinDockWidget *panel) {
        bool opened = false;
        QTimer::singleShot(0, panel, [&opened, panel] {
            if (auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget())) {
                opened = menu->actions().contains(panel->configureAction());
                menu->close();
            }
        });
        const QPoint pos = panel->widget()->geometry().center();
        QContextMenuEvent event(QContextMenuEvent::Mouse, pos, panel->mapToGlobal(pos));
        QCoreApplication::sendEvent(panel, &event);
        QCoreApplication::processEvents();
        return opened;
    };
    // The contents have a menu of their own.
    QVERIFY(!menuOpens(dock("foldersDock")));
    dock("foldersDock")->detach();
    QVERIFY(!menuOpens(dock("foldersDock")));
    if (DolphinDockWidget *ai = dock("aiDock")) {
        ai->show();
        QVERIFY(menuOpens(ai));
        ai->detach();
        QVERIFY(menuOpens(ai));
    }
}

void WhalePanelSettingsPageTest::testCanvasTabs()
{
#if HAVE_AI_CANVAS
    using Side = WhaleAiCanvasSettings::EnumTabPosition;
    const auto *tabs = dock("aiCanvasDock")->widget()->findChild<QTabWidget *>();
    QCOMPARE(tabs->tabPosition(), QTabWidget::West);
    openDialog(QStringLiteral("aiCanvasDock"));
    auto *box = m_page->findChild<QComboBox *>(QStringLiteral("canvasTabs"));
    QVERIFY(box && box->isVisible());
    QCOMPARE(box->currentData().toInt(), int(Side::Left));
    choose(box, Side::Top);
    QCOMPARE(tabs->tabPosition(), QTabWidget::West);
    m_dialog->findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Apply)->click();
    QCOMPARE(tabs->tabPosition(), QTabWidget::North); // at once
    m_page->restoreDefaults();
    QCOMPARE(box->currentData().toInt(), int(Side::Left));
    m_dialog->findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Apply)->click();
    QCOMPARE(tabs->tabPosition(), QTabWidget::West);
#else
    QSKIP("Built without the AI canvas");
#endif
}

QTEST_MAIN(WhalePanelSettingsPageTest)

#include "whalepanelsettingspagetest.moc"
