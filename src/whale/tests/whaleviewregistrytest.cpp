/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "whaleviewregistry.h"
#include "orcinus/fileoperations.h"
#include "orcinus/itemlist.h"
#include "orcinus/previewprovider.h"
#include "orcinus/treescanner.h"
#include "orcinus/version.h"
#include "orcinus/view.h"
#include "orcinus/viewcontext.h"
#include "orcinus/viewplugin.h"

#include <QJsonObject>
#include <QPointer>
#include <QRegularExpression>
#include <QTest>
#include <QWidget>

namespace
{
const QString helloId = QStringLiteral("whale_hello");
const QString wrongApiId = QStringLiteral("whale_test_wrongapi");

class EmptyItemList : public Orcinus::ItemList
{
public:
    explicit EmptyItemList(QObject *parent)
        : Orcinus::ItemList(parent)
    {
    }
};

class NoPreviews : public Orcinus::PreviewProvider
{
public:
    explicit NoPreviews(QObject *parent)
        : Orcinus::PreviewProvider(parent)
    {
    }
    bool isEnabled() const override
    {
        return false;
    }
    void requestPreviews(const KFileItemList &, const QSize &, qreal) override
    {
    }
    void cancel(const QList<QUrl> &) override
    {
    }
    void cancelAll() override
    {
    }
    bool isPending(const QUrl &) const override
    {
        return false;
    }
};

class NoFileOperations : public Orcinus::FileOperations
{
public:
    explicit NoFileOperations(QObject *parent)
        : Orcinus::FileOperations(parent)
    {
    }
    Qt::DropAction startDrag(const QList<QUrl> &, const QPixmap &) override
    {
        return Qt::IgnoreAction;
    }
    bool updateDropAction(QDragMoveEvent *, const QUrl &) override
    {
        return false;
    }
    bool drop(QDropEvent *, const QUrl &, QWidget *) override
    {
        return false;
    }
    Operations supportedOperations(const QList<QUrl> &) const override
    {
        return {};
    }
    void openItems(const QList<QUrl> &) override
    {
    }
    void openItemsWith(const QList<QUrl> &) override
    {
    }
    void showItemInFolder(const QUrl &) override
    {
    }
    void showProperties(const QList<QUrl> &) override
    {
    }
    void renameItems(const QList<QUrl> &) override
    {
    }
    void trashItems(const QList<QUrl> &) override
    {
    }
    void deleteItems(const QList<QUrl> &) override
    {
    }
    void copyItems(const QList<QUrl> &) override
    {
    }
    void cutItems(const QList<QUrl> &) override
    {
    }
    void copyLocations(const QList<QUrl> &) override
    {
    }
    void duplicateItems(const QList<QUrl> &) override
    {
    }
};

class NoTreeScanner : public Orcinus::TreeScanner
{
public:
    explicit NoTreeScanner(QObject *parent)
        : Orcinus::TreeScanner(parent)
    {
    }
    bool scan(const QUrl &, const Options &) override
    {
        return false;
    }
    void cancel() override
    {
    }
    bool isRunning() const override
    {
        return false;
    }
};

class TestContext : public Orcinus::ViewContext
{
public:
    QUrl url() const override
    {
        return m_url;
    }

    Orcinus::ItemList *items() const override
    {
        return m_items;
    }

    bool isLoading() const override
    {
        return false;
    }

    Orcinus::Selection selection() const override
    {
        return m_selection;
    }

    void setSelection(const Orcinus::Selection &selection) override
    {
        m_selection = selection;
    }

    void activateItems(const QList<QUrl> &urls) override
    {
        Q_UNUSED(urls)
    }

    void openFolder(const QUrl &url) override
    {
        Q_UNUSED(url)
    }

    void requestContextMenu(const QPoint &globalPos, const QUrl &url) override
    {
        Q_UNUSED(globalPos)
        Q_UNUSED(url)
    }

    void requestItemInfo(const QUrl &url) override
    {
        Q_UNUSED(url)
    }

    Orcinus::PreviewProvider *previews() const override
    {
        return m_previews;
    }

    Orcinus::FileOperations *fileOperations() const override
    {
        return m_fileOperations;
    }

    Orcinus::TreeScanner *treeScanner() const override
    {
        return m_treeScanner;
    }

    void setUrl(const QUrl &url)
    {
        m_url = url;
        Q_EMIT urlChanged(url);
    }

private:
    QUrl m_url = QUrl::fromLocalFile(QStringLiteral("/tmp"));
    EmptyItemList *const m_items = new EmptyItemList(this);
    NoPreviews *const m_previews = new NoPreviews(this);
    NoFileOperations *const m_fileOperations = new NoFileOperations(this);
    NoTreeScanner *const m_treeScanner = new NoTreeScanner(this);
    Orcinus::Selection m_selection;
};

bool containsPlugin(const QList<KPluginMetaData> &plugins, const QString &pluginId)
{
    return std::any_of(plugins.cbegin(), plugins.cend(), [&pluginId](const KPluginMetaData &metaData) {
        return metaData.pluginId() == pluginId;
    });
}

void ignoreWrongApiWarning()
{
    QTest::ignoreMessage(
        QtWarningMsg,
        QRegularExpression(QStringLiteral("^Ignoring view plugin .*whale_test_wrongapi.* plugin API version %1\\.%2, but this Orcinus provides version %1\\.%3")
                               .arg(ORCINUS_PLUGIN_API_VERSION_MAJOR)
                               .arg(ORCINUS_PLUGIN_API_VERSION_MINOR + 1)
                               .arg(ORCINUS_PLUGIN_API_VERSION_MINOR)));
}
}

class WhaleViewRegistryTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();

    void testDiscovery();
    void testProductViews();
    void testWrongApiVersionIsRejectedWithoutLoading();
    void testIsCompatible_data();
    void testIsCompatible();
    void testApiVersionRule_data();
    void testApiVersionRule();
    void testUnknownPlugin();
    void testInstantiation();
    void testCreateViewAndWidget();
};

void WhaleViewRegistryTest::initTestCase()
{
    // Only search the plugins built in this tree, never installed ones.
    QCoreApplication::setLibraryPaths(
        {QStringLiteral(WHALE_TEST_PLUGIN_DIR), QStringLiteral(WHALE_TEST_VIEW_PLUGIN_DIR), QStringLiteral(WHALE_TEST_EXTRA_PLUGIN_DIR)});
    qunsetenv("WHALE_TEST_WRONGAPI_LOADED");
}

void WhaleViewRegistryTest::testDiscovery()
{
    WhaleViewRegistry registry;
    ignoreWrongApiWarning();
    const QList<KPluginMetaData> plugins = registry.plugins();

    QVERIFY(containsPlugin(plugins, helloId));
    const KPluginMetaData hello = registry.pluginMetaData(helloId);
    QVERIFY(hello.isValid());
    QCOMPARE(hello.name(), QStringLiteral("Hello"));
    QCOMPARE(hello.rawData().value(QLatin1String(ORCINUS_PLUGIN_API_VERSION_KEY)).toString(), QStringLiteral(ORCINUS_PLUGIN_API_VERSION_STRING));
    QVERIFY(hello.fileName().contains(QLatin1String("orcinus/views/")));
}

void WhaleViewRegistryTest::testProductViews()
{
    // The product's view plugins are the real views only: the test views are test fixtures
    // in a plugin directory of their own, which a Whale never searches.
    const QStringList libraryPaths = QCoreApplication::libraryPaths();
    QCoreApplication::setLibraryPaths({QStringLiteral(WHALE_TEST_PLUGIN_DIR)});
    WhaleViewRegistry registry;
    const QList<KPluginMetaData> plugins = registry.plugins();
    QCoreApplication::setLibraryPaths(libraryPaths);

    QVERIFY(containsPlugin(plugins, QStringLiteral("orcinus_treemap")));
    QVERIFY(!containsPlugin(plugins, helloId));
    QVERIFY(!containsPlugin(plugins, QStringLiteral("whale_testlist")));
}

void WhaleViewRegistryTest::testWrongApiVersionIsRejectedWithoutLoading()
{
    // The test plugin is visible in the namespace…
    QVERIFY(containsPlugin(KPluginMetaData::findPlugins(WhaleViewRegistry::pluginNamespace()), wrongApiId));

    // …but the registry rejects it with a warning and does not offer it.
    WhaleViewRegistry registry;
    ignoreWrongApiWarning();
    QVERIFY(!containsPlugin(registry.plugins(), wrongApiId));
    QVERIFY(!registry.pluginMetaData(wrongApiId).isValid());

    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("^No compatible view plugin with the ID .*whale_test_wrongapi")));
    QCOMPARE(registry.plugin(wrongApiId), nullptr);

    // Its library has never been loaded.
    QVERIFY(!qEnvironmentVariableIsSet("WHALE_TEST_WRONGAPI_LOADED"));
}

void WhaleViewRegistryTest::testIsCompatible_data()
{
    QTest::addColumn<QJsonObject>("json");
    QTest::addColumn<bool>("compatible");
    QTest::addColumn<QString>("reason");

    const QJsonObject kplugin{{QStringLiteral("Id"), QStringLiteral("whale_test")}};
    const QString key = QStringLiteral(ORCINUS_PLUGIN_API_VERSION_KEY);
    const QString own = QStringLiteral(ORCINUS_PLUGIN_API_VERSION_STRING);
    const QString newer = QStringLiteral("%1.%2").arg(ORCINUS_PLUGIN_API_VERSION_MAJOR).arg(ORCINUS_PLUGIN_API_VERSION_MINOR + 1);

    QTest::newRow("matching version") << QJsonObject{{QStringLiteral("KPlugin"), kplugin}, {key, own}} << true << QString();
    QTest::newRow("newer version") << QJsonObject{{QStringLiteral("KPlugin"), kplugin}, {key, newer}} << false
                                   << QStringLiteral("built for plugin API version %1").arg(newer);
    QTest::newRow("missing version") << QJsonObject{{QStringLiteral("KPlugin"), kplugin}} << false << QStringLiteral("has no \"%1\" entry").arg(key);
    QTest::newRow("version as number") << QJsonObject{{QStringLiteral("KPlugin"), kplugin}, {key, 0.1}} << false << QStringLiteral("is not a string");
    QTest::newRow("old key of API 10") << QJsonObject{{QStringLiteral("KPlugin"), kplugin}, {QStringLiteral("X-Orcinus-ViewApiVersion"), 10}} << false
                                       << QStringLiteral("has no \"%1\" entry").arg(key);
}

void WhaleViewRegistryTest::testApiVersionRule_data()
{
    QTest::addColumn<QString>("pluginVersion");
    QTest::addColumn<int>("hostMajor");
    QTest::addColumn<int>("hostMinor");
    QTest::addColumn<bool>("compatible");

    // Preview (0.N): only the exact version.
    QTest::newRow("preview, same") << QStringLiteral("0.3") << 0 << 3 << true;
    QTest::newRow("preview, older minor") << QStringLiteral("0.2") << 0 << 3 << false;
    QTest::newRow("preview, newer minor") << QStringLiteral("0.4") << 0 << 3 << false;
    QTest::newRow("preview host, stable plugin") << QStringLiteral("1.0") << 0 << 3 << false;
    // Stable: same major version, minor not newer.
    QTest::newRow("stable, same") << QStringLiteral("1.2") << 1 << 2 << true;
    QTest::newRow("stable, older minor") << QStringLiteral("1.0") << 1 << 2 << true;
    QTest::newRow("stable, newer minor") << QStringLiteral("1.3") << 1 << 2 << false;
    QTest::newRow("stable, other major") << QStringLiteral("2.0") << 1 << 2 << false;
    QTest::newRow("stable host, preview plugin") << QStringLiteral("0.9") << 1 << 2 << false;
    // Malformed.
    QTest::newRow("no minor") << QStringLiteral("1") << 1 << 0 << false;
    QTest::newRow("patch level") << QStringLiteral("1.0.0") << 1 << 0 << false;
    QTest::newRow("text") << QStringLiteral("one.zero") << 1 << 0 << false;
    QTest::newRow("empty") << QString() << 1 << 0 << false;
}

void WhaleViewRegistryTest::testApiVersionRule()
{
    QFETCH(QString, pluginVersion);
    QFETCH(int, hostMajor);
    QFETCH(int, hostMinor);
    QFETCH(bool, compatible);

    QString reason;
    QCOMPARE(WhaleViewRegistry::isApiVersionCompatible(pluginVersion, hostMajor, hostMinor, &reason), compatible);
    QCOMPARE(reason.isEmpty(), compatible);
}

void WhaleViewRegistryTest::testIsCompatible()
{
    QFETCH(QJsonObject, json);
    QFETCH(bool, compatible);
    QFETCH(QString, reason);

    const KPluginMetaData metaData(json, QStringLiteral("/plugins/orcinus/views/whale_test.so"));
    QString actualReason;
    QCOMPARE(WhaleViewRegistry::isCompatible(metaData, &actualReason), compatible);
    if (compatible) {
        QVERIFY(actualReason.isEmpty());
    } else {
        QVERIFY2(actualReason.contains(reason), qPrintable(actualReason));
    }
}

void WhaleViewRegistryTest::testUnknownPlugin()
{
    WhaleViewRegistry registry;
    ignoreWrongApiWarning();
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("^No compatible view plugin with the ID .*does_not_exist")));
    QCOMPARE(registry.plugin(QStringLiteral("does_not_exist")), nullptr);
}

void WhaleViewRegistryTest::testInstantiation()
{
    WhaleViewRegistry registry;
    ignoreWrongApiWarning();
    Orcinus::ViewPlugin *plugin = registry.plugin(helloId);
    QVERIFY(plugin);
    QCOMPARE(plugin->parent(), &registry);
    QVERIFY(plugin->supportsUrl(QUrl::fromLocalFile(QStringLiteral("/"))));

    // The instance is created once and reused.
    QCOMPARE(registry.plugin(helloId), plugin);
}

void WhaleViewRegistryTest::testCreateViewAndWidget()
{
    WhaleViewRegistry registry;
    ignoreWrongApiWarning();
    Orcinus::ViewPlugin *plugin = registry.plugin(helloId);
    QVERIFY(plugin);

    TestContext context;
    QObject owner;
    Orcinus::View *view = plugin->createView(&context, &owner);
    QVERIFY(view);
    QCOMPARE(view->parent(), &owner);
    QCOMPARE(view->capabilities(), Orcinus::ViewCapabilities());
    QVERIFY(view->saveState().isEmpty());

    QPointer<QWidget> widget = view->widget();
    QVERIFY(widget);
    QCOMPARE(view->widget(), widget.data()); // stable for the lifetime of the view
    QVERIFY(widget->property("text").toString().contains(QLatin1String("/tmp")));

    // The view reaches the host only through its context.
    const QUrl url = QUrl::fromLocalFile(QStringLiteral("/somewhere/else"));
    context.setUrl(url);
    QVERIFY(widget->property("text").toString().contains(QLatin1String("/somewhere/else")));

    view->activate();
    view->deactivate();

    // The view owns its widget.
    delete view;
    QVERIFY(!widget);
}

QTEST_MAIN(WhaleViewRegistryTest)

#include "whaleviewregistrytest.moc"
