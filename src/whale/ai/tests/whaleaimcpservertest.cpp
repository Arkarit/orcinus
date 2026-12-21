/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "whaleaimcpserver.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLocalSocket>
#include <QProcess>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <cstring>

#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

/** The back channel of the AI agents (AI6): WhaleAiMcpServer and the relay orcinus-mcp. */
class WhaleAiMcpServerTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initialize();
    void toolsList();
    void serializeOrder();
    void errors();
    void location();
    void selection();
    void setLocation();
    void selectItems();
    void access();
    void listActions();
    void triggerAction();
    void windowTools();
    void pluginTools();
    void pluginToolArguments();
    void pluginToolConfirm();
    void pluginToolCancel();
    void ownTool();
    void socketFolder();
    void relay();
    void wrongToken();
    void tooLong();
    void leftovers();

private:
    static QJsonObject request(WhaleAiMcpServer &server, const QString &method, const QJsonObject &params = {});
    static QJsonObject toolResult(WhaleAiMcpServer &server, const QString &tool, const QJsonObject &arguments = {}, bool *error = nullptr);
};

QJsonObject WhaleAiMcpServerTest::request(WhaleAiMcpServer &server, const QString &method, const QJsonObject &params)
{
    return server.handle({{QStringLiteral("jsonrpc"), QStringLiteral("2.0")},
                          {QStringLiteral("id"), 1},
                          {QStringLiteral("method"), method},
                          {QStringLiteral("params"), params}});
}

QJsonObject WhaleAiMcpServerTest::toolResult(WhaleAiMcpServer &server, const QString &tool, const QJsonObject &arguments, bool *error)
{
    const QJsonObject result = request(server, QStringLiteral("tools/call"), {{QStringLiteral("name"), tool}, {QStringLiteral("arguments"), arguments}})
                                   .value(QLatin1String("result"))
                                   .toObject();
    if (error) {
        *error = result.value(QLatin1String("isError")).toBool();
    }
    // The text says the same as the structured content.
    const QJsonObject structured = result.value(QLatin1String("structuredContent")).toObject();
    const QString text = result.value(QLatin1String("content")).toArray().first().toObject().value(QLatin1String("text")).toString();
    if (QJsonDocument::fromJson(text.toUtf8()).object() != structured) {
        return QJsonObject{{QStringLiteral("mismatch"), text}};
    }
    return structured;
}

void WhaleAiMcpServerTest::initialize()
{
    WhaleAiMcpServer server;
    QJsonObject result = request(server, QStringLiteral("initialize"), {{QStringLiteral("protocolVersion"), QStringLiteral("2025-03-26")}})
                             .value(QLatin1String("result"))
                             .toObject();
    QCOMPARE(result.value(QLatin1String("protocolVersion")).toString(), QStringLiteral("2025-03-26"));
    QVERIFY(result.value(QLatin1String("capabilities")).toObject().contains(QLatin1String("tools")));
    QCOMPARE(result.value(QLatin1String("serverInfo")).toObject().value(QLatin1String("name")).toString(), QStringLiteral("orcinus"));
    // One we do not know: the newest we speak.
    result = request(server, QStringLiteral("initialize"), {{QStringLiteral("protocolVersion"), QStringLiteral("2099-01-01")}})
                 .value(QLatin1String("result"))
                 .toObject();
    QCOMPARE(result.value(QLatin1String("protocolVersion")).toString(), QStringLiteral("2025-06-18"));
    // Notifications get no answer.
    QVERIFY(
        server.handle({{QStringLiteral("jsonrpc"), QStringLiteral("2.0")}, {QStringLiteral("method"), QStringLiteral("notifications/initialized")}}).isEmpty());
    QVERIFY(request(server, QStringLiteral("ping")).contains(QLatin1String("result")));
}

void WhaleAiMcpServerTest::toolsList()
{
    WhaleAiMcpServer server;
    const QJsonArray tools = request(server, QStringLiteral("tools/list")).value(QLatin1String("result")).toObject().value(QLatin1String("tools")).toArray();
    QStringList names;
    for (const QJsonValue &tool : tools) {
        names.append(tool.toObject().value(QLatin1String("name")).toString());
        QCOMPARE(tool.toObject().value(QLatin1String("inputSchema")).toObject().value(QLatin1String("type")).toString(), QStringLiteral("object"));
        const QJsonObject annotations = tool.toObject().value(QLatin1String("annotations")).toObject();
        // Only the get_ and list_ tools leave the view as it is; none of them changes a file.
        QCOMPARE(annotations.value(QLatin1String("readOnlyHint")).toBool(),
                 names.last().startsWith(QLatin1String("get_")) || names.last().startsWith(QLatin1String("list_")));
        QVERIFY(!annotations.value(QLatin1String("destructiveHint")).toBool());
        QVERIFY(!tool.toObject().value(QLatin1String("description")).toString().isEmpty());
    }
    QCOMPARE(names,
             (QStringList{QStringLiteral("get_location"),
                          QStringLiteral("get_selection"),
                          QStringLiteral("set_location"),
                          QStringLiteral("select_items"),
                          QStringLiteral("list_actions"),
                          QStringLiteral("trigger_action")}));
    QCOMPARE(tools.at(2).toObject().value(QLatin1String("inputSchema")).toObject().value(QLatin1String("required")).toArray(),
             QJsonArray{QStringLiteral("path")});
}

void WhaleAiMcpServerTest::serializeOrder()
{
    // Schema properties come out in their listed order (local models only accept that order),
    // unlisted ones after them; the order key itself is not sent, and nothing else changes.
    const QString orderKey = WhaleAiMcpServer::propertyOrderKey();
    const QJsonObject item{{QStringLiteral("type"), QStringLiteral("object")},
                           {QStringLiteral("properties"),
                            QJsonObject{{QStringLiteral("after"), QJsonObject{{QStringLiteral("type"), QStringLiteral("string")}}},
                                        {QStringLiteral("extra"), QJsonObject{{QStringLiteral("type"), QStringLiteral("string")}}},
                                        {QStringLiteral("title"), QJsonObject{{QStringLiteral("type"), QStringLiteral("string")}}},
                                        {QStringLiteral("type"), QJsonObject{{QStringLiteral("type"), QStringLiteral("string")}}}}},
                           {orderKey, QJsonArray{QStringLiteral("type"), QStringLiteral("title"), QStringLiteral("missing"), QStringLiteral("after")}}};
    const QJsonObject message{{QStringLiteral("id"), 7},
                              {QStringLiteral("text"), QStringLiteral("\"quoted\" \u00e4\n")},
                              {QStringLiteral("items"), QJsonArray{item, QJsonValue::Null, true, 1.5}}};
    const QByteArray json = WhaleAiMcpServer::serialize(message);
    QVERIFY(!json.contains('\n'));
    QVERIFY(!json.contains(orderKey.toUtf8()));
    const qsizetype type = json.indexOf("\"type\":{");
    const qsizetype title = json.indexOf("\"title\":{");
    const qsizetype after = json.indexOf("\"after\":{");
    const qsizetype extra = json.indexOf("\"extra\":{");
    QVERIFY(type >= 0 && type < title && title < after && after < extra);

    QJsonParseError error;
    const QJsonDocument parsed = QJsonDocument::fromJson(json, &error);
    QCOMPARE(error.error, QJsonParseError::NoError);
    QJsonObject expectedItem = item;
    expectedItem.remove(orderKey);
    QJsonObject expected = message;
    expected.insert(QStringLiteral("items"), QJsonArray{expectedItem, QJsonValue::Null, true, 1.5});
    QCOMPARE(parsed.object(), expected);
}

void WhaleAiMcpServerTest::errors()
{
    WhaleAiMcpServer server;
    QCOMPARE(request(server, QStringLiteral("resources/list")).value(QLatin1String("error")).toObject().value(QLatin1String("code")).toInt(), -32601);
    QCOMPARE(request(server, QStringLiteral("tools/call"), {{QStringLiteral("name"), QStringLiteral("rm_rf")}})
                 .value(QLatin1String("error"))
                 .toObject()
                 .value(QLatin1String("code"))
                 .toInt(),
             -32602);
    // A response to nothing we asked is ignored.
    QVERIFY(server.handle({{QStringLiteral("id"), 5}, {QStringLiteral("result"), QJsonObject()}}).isEmpty());
}

void WhaleAiMcpServerTest::location()
{
    WhaleAiMcpServer server;
    // No provider, or not a local folder.
    QJsonObject result = toolResult(server, QStringLiteral("get_location"));
    QVERIFY(result.value(QLatin1String("folder")).isNull());
    QVERIFY(result.contains(QLatin1String("note")));

    server.setContextProvider([] {
        return WhaleAiContext{QStringLiteral("/home/u/work"), {}, QStringLiteral("/home/u/private"), {}};
    });
    QSignalSpy called(&server, &WhaleAiMcpServer::toolCalled);
    result = toolResult(server, QStringLiteral("get_location"));
    QCOMPARE(result,
             (QJsonObject{{QStringLiteral("folder"), QStringLiteral("/home/u/work")}, {QStringLiteral("otherFolder"), QStringLiteral("/home/u/private")}}));
    QCOMPARE(called.size(), 1);
    QCOMPARE(called.first().at(0).toString(), QStringLiteral("get_location"));
}

void WhaleAiMcpServerTest::selection()
{
    WhaleAiMcpServer server;
    QStringList many;
    for (int i = 0; i < WhaleAiMcpServer::MaxSelection + 20; ++i) {
        many.append(QStringLiteral("/w/f%1").arg(i));
    }
    QStringList selection{QStringLiteral("/w/a"), QStringLiteral("/elsewhere/b")};
    server.setContextProvider([&] {
        return WhaleAiContext{QStringLiteral("/w"), selection, {}, {}};
    });
    QJsonObject result = toolResult(server, QStringLiteral("get_selection"));
    QCOMPARE(result.value(QLatin1String("count")).toInt(), 2);
    QVERIFY(!result.value(QLatin1String("truncated")).toBool());
    QCOMPARE(result.value(QLatin1String("items")).toArray(), (QJsonArray{QStringLiteral("/w/a"), QStringLiteral("/elsewhere/b")}));

    selection = many;
    result = toolResult(server, QStringLiteral("get_selection"));
    QCOMPARE(result.value(QLatin1String("count")).toInt(), many.size());
    QCOMPARE(result.value(QLatin1String("items")).toArray().size(), WhaleAiMcpServer::MaxSelection);
    QVERIFY(result.value(QLatin1String("truncated")).toBool());
}

void WhaleAiMcpServerTest::setLocation()
{
    QTemporaryDir shared;
    QTemporaryDir other;
    QVERIFY(shared.isValid() && other.isValid());
    QVERIFY(QDir(shared.path()).mkdir(QStringLiteral("sub")));
    QFile file(shared.filePath(QStringLiteral("file.txt")));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.close();

    WhaleAiMcpServer server;
    QStringList opened;
    auto setLocation = [&server](const QString &path, bool *error) {
        return toolResult(server, QStringLiteral("set_location"), {{QStringLiteral("path"), path}}, error);
    };
    bool error = false;
    // Without the window: an error, nothing happens.
    setLocation(shared.path(), &error);
    QVERIFY(error);
    WhaleAiViewActions actions;
    actions.openFolder = [&](const QString &folder) {
        opened.append(folder);
    };
    server.setViewActions(actions);
    QSignalSpy set(&server, &WhaleAiMcpServer::locationSet);

    QJsonObject result = setLocation(shared.filePath(QStringLiteral("sub/../sub/")), &error);
    QVERIFY(!error);
    QCOMPARE(result.value(QLatin1String("folder")).toString(), shared.filePath(QStringLiteral("sub")));
    QCOMPARE(opened, QStringList{shared.filePath(QStringLiteral("sub"))});
    QCOMPARE(set.size(), 1);

    // Any folder: there is no sandbox (removed after AI5e).
    setLocation(other.path(), &error);
    QVERIFY(!error);
    QCOMPARE(opened.last(), other.path());
    // Inside: missing, a file, relative, no path.
    setLocation(shared.filePath(QStringLiteral("nothing")), &error);
    QVERIFY(error);
    setLocation(file.fileName(), &error);
    QVERIFY(error);
    setLocation(QStringLiteral("sub"), &error);
    QVERIFY(error);
    toolResult(server, QStringLiteral("set_location"), {}, &error);
    QVERIFY(error);
    QCOMPARE(opened.size(), 2);
    QCOMPARE(set.size(), 2);
}

void WhaleAiMcpServerTest::selectItems()
{
    QTemporaryDir shared;
    QVERIFY(shared.isValid());
    for (const char *name : {"a.txt", "b.txt", "c d.txt"}) {
        QFile file(shared.filePath(QString::fromLatin1(name)));
        QVERIFY(file.open(QIODevice::WriteOnly));
    }
    QVERIFY(QDir(shared.path()).mkpath(QStringLiteral("sub/deep")));
    QString folder = shared.path();
    WhaleAiMcpServer server;
    server.setContextProvider([&] {
        return WhaleAiContext{folder, {}, {}, {}};
    });
    QStringList selected;
    WhaleAiViewActions actions;
    actions.select = [&](const QStringList &paths) {
        selected = paths;
    };
    server.setViewActions(actions);
    QSignalSpy spy(&server, &WhaleAiMcpServer::itemsSelected);
    auto select = [&server](const QStringList &items, bool *error) {
        return toolResult(server, QStringLiteral("select_items"), {{QStringLiteral("items"), QJsonArray::fromStringList(items)}}, error);
    };
    bool error = false;
    QJsonObject result = select({QStringLiteral("a.txt"),
                                 shared.filePath(QStringLiteral("c d.txt")),
                                 QStringLiteral("sub"),
                                 QStringLiteral("a.txt"),
                                 QStringLiteral("missing"),
                                 QStringLiteral("sub/deep"),
                                 QStringLiteral(".."),
                                 shared.filePath(QStringLiteral("sub/deep")),
                                 QStringLiteral("/etc/passwd")},
                                &error);
    QVERIFY(!error);
    QCOMPARE(selected,
             (QStringList{shared.filePath(QStringLiteral("a.txt")), shared.filePath(QStringLiteral("c d.txt")), shared.filePath(QStringLiteral("sub"))}));
    QCOMPARE(result.value(QLatin1String("selected")).toInt(), 3);
    QCOMPARE(result.value(QLatin1String("notFound")).toArray(),
             (QJsonArray{QStringLiteral("missing"),
                         QStringLiteral("sub/deep"),
                         QStringLiteral(".."),
                         shared.filePath(QStringLiteral("sub/deep")),
                         QStringLiteral("/etc/passwd")}));
    QCOMPARE(spy.size(), 1);
    QCOMPARE(spy.first().at(0).toInt(), 3);

    // Nothing found: the selection stays.
    selected.clear();
    result = select({QStringLiteral("missing")}, &error);
    QVERIFY(!error);
    QVERIFY(selected.isEmpty());
    QCOMPARE(spy.size(), 1);

    // Too many, no list, or no local folder.
    QStringList many;
    for (int i = 0; i <= WhaleAiMcpServer::MaxSelection; ++i) {
        many.append(QStringLiteral("a.txt"));
    }
    select(many, &error);
    QVERIFY(error);
    toolResult(server, QStringLiteral("select_items"), {{QStringLiteral("items"), QStringLiteral("a.txt")}}, &error);
    QVERIFY(error);
    folder.clear();
    select({QStringLiteral("a.txt")}, &error);
    QVERIFY(error);
    QVERIFY(selected.isEmpty());
}

void WhaleAiMcpServerTest::access()
{
    using A = WhaleAiUiActions::Access;
    QCOMPARE(WhaleAiUiActions::access(QStringLiteral("details")), A::Allowed);
    QCOMPARE(WhaleAiUiActions::access(QStringLiteral("show_hidden_files")), A::Allowed);
    QCOMPARE(WhaleAiUiActions::access(QStringLiteral("deletefile")), A::FileOperation);
    QCOMPARE(WhaleAiUiActions::access(QStringLiteral("edit_undo")), A::FileOperation);
    QCOMPARE(WhaleAiUiActions::access(QStringLiteral("act_as_admin")), A::WayOut);
    QCOMPARE(WhaleAiUiActions::access(QStringLiteral("open_terminal")), A::WayOut);
    QCOMPARE(WhaleAiUiActions::access(QStringLiteral("options_configure")), A::Dialog);
    QCOMPARE(WhaleAiUiActions::access(QStringLiteral("show_ai_panel")), A::Window);
    QCOMPARE(WhaleAiUiActions::access(QStringLiteral("whale_save_last_style")), A::SavedData);
    QCOMPARE(WhaleAiUiActions::access(QStringLiteral("whale_test_caps")), A::Window);
    QCOMPARE(WhaleAiUiActions::access(QStringLiteral("servicemenu_konsolerun.desktop::runInKonsole")), A::WayOut);
    QCOMPARE(WhaleAiUiActions::access(QStringLiteral("someplugin::doit")), A::WayOut);
    QCOMPARE(WhaleAiUiActions::access(QStringLiteral("help_about_app")), A::Dialog);
    QCOMPARE(WhaleAiUiActions::access(QStringLiteral("plugin_orcinusgit_push")), A::Plugin);
    QCOMPARE(WhaleAiUiActions::access(QStringLiteral("plugin_orcinusgit_menu")), A::Plugin);
    QCOMPARE(WhaleAiUiActions::access(QStringLiteral("show_plugin_orcinusgit_workbench_panel")), A::Allowed);
    QVERIFY(!WhaleAiUiActions::reason(A::Plugin).isEmpty());
    QCOMPARE(WhaleAiUiActions::access(QStringLiteral("edit_bookmarks")), A::WayOut);
    QVERIFY(WhaleAiUiActions::reason(A::Allowed).isEmpty());
    QVERIFY(!WhaleAiUiActions::reason(A::FileOperation).isEmpty());
}

namespace
{
/** A window with a few commands: view modes (exclusive), hidden files (on/off), a disabled one, blocked ones. */
struct FakeWindow {
    QList<WhaleAiUiAction> actions{
        {QStringLiteral("icons"), QStringLiteral("Icons"), {}, QStringLiteral("View ▸ View Mode"), true, true, true, true},
        {QStringLiteral("details"), QStringLiteral("Details"), QStringLiteral("Details view"), QStringLiteral("View ▸ View Mode"), true, false, true, true},
        {QStringLiteral("show_hidden_files"), QStringLiteral("Show Hidden Files"), {}, QStringLiteral("View"), true, false, true, false},
        {QStringLiteral("go_back"), QStringLiteral("Back"), {}, QStringLiteral("Go"), false, false, false, false},
        {QStringLiteral("go_home"), QStringLiteral("Home"), {}, QStringLiteral("Go"), false, false, true, false},
        {QStringLiteral("deletefile"), QStringLiteral("Delete…"), {}, QStringLiteral("File"), false, false, true, false},
        {QStringLiteral("options_configure"), QStringLiteral("Configure…"), {}, QStringLiteral("Settings"), false, false, true, false},
        {QStringLiteral("plugin_orcinusgit_push"), QStringLiteral("Push"), {}, QStringLiteral("Git"), false, false, true, false},
    };
    QStringList triggered;
    QList<int> panes;
    bool split = false;

    WhaleAiViewActions viewActions()
    {
        WhaleAiViewActions result;
        result.actions = [this] {
            return actions;
        };
        result.trigger = [this](const QString &name) {
            triggered.append(name);
            for (WhaleAiUiAction &action : actions) {
                if (action.name == name && action.checkable) {
                    action.checked = action.exclusive ? true : !action.checked;
                }
            }
            if (name == QLatin1String("details")) {
                actions[0].checked = false;
            }
        };
        result.activatePane = [this](int pane) {
            panes.append(pane);
            return split;
        };
        result.viewState = [this] {
            return QJsonObject{{QStringLiteral("mode"), actions[1].checked ? QStringLiteral("details") : QStringLiteral("icons")}};
        };
        return result;
    }
};
}

void WhaleAiMcpServerTest::listActions()
{
    WhaleAiMcpServer server;
    bool error = false;
    // Without the window: an error.
    toolResult(server, QStringLiteral("list_actions"), {}, &error);
    QVERIFY(error);

    FakeWindow window;
    server.setViewActions(window.viewActions());
    QJsonObject result = toolResult(server, QStringLiteral("list_actions"), {}, &error);
    QVERIFY(!error);
    QStringList names;
    for (const QJsonValue &action : result.value(QLatin1String("actions")).toArray()) {
        names.append(action.toObject().value(QLatin1String("name")).toString());
    }
    // Blocked ones are not offered at all.
    QCOMPARE(names,
             (QStringList{QStringLiteral("icons"),
                          QStringLiteral("details"),
                          QStringLiteral("show_hidden_files"),
                          QStringLiteral("go_back"),
                          QStringLiteral("go_home")}));
    QCOMPARE(result.value(QLatin1String("count")).toInt(), 5);
    const QJsonArray actions = result.value(QLatin1String("actions")).toArray();
    // Short: no tooltip that only repeats the text, state only where it means something.
    QCOMPARE(actions.at(1).toObject(),
             (QJsonObject{{QStringLiteral("name"), QStringLiteral("details")},
                          {QStringLiteral("text"), QStringLiteral("Details")},
                          {QStringLiteral("menu"), QStringLiteral("View ▸ View Mode")},
                          {QStringLiteral("tip"), QStringLiteral("Details view")},
                          {QStringLiteral("checked"), false},
                          {QStringLiteral("exclusive"), true}}));
    QCOMPARE(actions.at(4).toObject(),
             (QJsonObject{{QStringLiteral("name"), QStringLiteral("go_home")},
                          {QStringLiteral("text"), QStringLiteral("Home")},
                          {QStringLiteral("menu"), QStringLiteral("Go")}}));
    QCOMPARE(actions.at(3).toObject().value(QLatin1String("enabled")), QJsonValue(false));

    // Filter: all words, any case, in name, text, menu or tooltip.
    result = toolResult(server, QStringLiteral("list_actions"), {{QStringLiteral("filter"), QStringLiteral("view MODE")}}, &error);
    QCOMPARE(result.value(QLatin1String("count")).toInt(), 2);
    result = toolResult(server, QStringLiteral("list_actions"), {{QStringLiteral("filter"), QStringLiteral("hidden view")}}, &error);
    QCOMPARE(result.value(QLatin1String("count")).toInt(), 1);
    result = toolResult(server, QStringLiteral("list_actions"), {{QStringLiteral("filter"), QStringLiteral("delete")}}, &error);
    QCOMPARE(result.value(QLatin1String("count")).toInt(), 0);
    toolResult(server, QStringLiteral("list_actions"), {{QStringLiteral("filter"), 3}}, &error);
    QVERIFY(error);
    QVERIFY(window.triggered.isEmpty());
}

void WhaleAiMcpServerTest::triggerAction()
{
    WhaleAiMcpServer server;
    FakeWindow window;
    auto trigger = [&server](const QJsonObject &arguments, bool *error) {
        return toolResult(server, QStringLiteral("trigger_action"), arguments, error);
    };
    auto name = [](const QString &name) {
        return QJsonObject{{QStringLiteral("name"), name}};
    };
    bool error = false;
    // Without the window: an error, nothing happens.
    trigger(name(QStringLiteral("details")), &error);
    QVERIFY(error);
    server.setViewActions(window.viewActions());
    QSignalSpy spy(&server, &WhaleAiMcpServer::actionTriggered);

    // Blocked, unknown, disabled, wrong arguments: errors, nothing triggered.
    QJsonObject result = trigger(name(QStringLiteral("deletefile")), &error);
    QVERIFY(error);
    QVERIFY(result.value(QLatin1String("error")).toString().contains(QLatin1String("own tools")));
    trigger(name(QStringLiteral("options_configure")), &error);
    QVERIFY(error);
    result = trigger(name(QStringLiteral("plugin_orcinusgit_push")), &error);
    QVERIFY(error);
    QVERIFY(result.value(QLatin1String("error")).toString().contains(QLatin1String("plugin")));
    trigger(name(QStringLiteral("rm_rf")), &error);
    QVERIFY(error);
    trigger(name(QStringLiteral("go_back")), &error);
    QVERIFY(error);
    trigger({}, &error);
    QVERIFY(error);
    trigger({{QStringLiteral("name"), QStringLiteral("go_home")}, {QStringLiteral("checked"), true}}, &error);
    QVERIFY(error);
    trigger({{QStringLiteral("name"), QStringLiteral("show_hidden_files")}, {QStringLiteral("checked"), QStringLiteral("yes")}}, &error);
    QVERIFY(error);
    // One of a group cannot be turned off, only another one on.
    trigger({{QStringLiteral("name"), QStringLiteral("icons")}, {QStringLiteral("checked"), false}}, &error);
    QVERIFY(error);
    QVERIFY(window.triggered.isEmpty());
    QCOMPARE(spy.count(), 0);

    // A plain command; the state afterwards comes back, with the view as it is now.
    result = trigger(name(QStringLiteral("go_home")), &error);
    QVERIFY(!error);
    QCOMPARE(result.value(QLatin1String("view")).toObject().value(QLatin1String("mode")).toString(), QStringLiteral("icons"));
    QCOMPARE(window.triggered, QStringList{QStringLiteral("go_home")});
    QCOMPARE(spy.count(), 1);
    // On/off with the state wanted: toggles once, then nothing.
    result = trigger({{QStringLiteral("name"), QStringLiteral("show_hidden_files")}, {QStringLiteral("checked"), true}}, &error);
    QVERIFY(!error);
    QCOMPARE(result.value(QLatin1String("checked")), QJsonValue(true));
    QCOMPARE(spy.count(), 2);
    QCOMPARE(spy.last().first().value<WhaleAiUiAction>().checked, true);
    result = trigger({{QStringLiteral("name"), QStringLiteral("show_hidden_files")}, {QStringLiteral("checked"), true}}, &error);
    QVERIFY(!error);
    QCOMPARE(result.value(QLatin1String("unchanged")), QJsonValue(true));
    QCOMPARE(window.triggered.count(QStringLiteral("show_hidden_files")), 1);
    QCOMPARE(spy.count(), 2);
    // Exclusive: turning on another one.
    result = trigger({{QStringLiteral("name"), QStringLiteral("details")}, {QStringLiteral("checked"), true}}, &error);
    QVERIFY(!error);
    QCOMPARE(result.value(QLatin1String("checked")), QJsonValue(true));
    QCOMPARE(window.actions.at(0).checked, false);

    // Pane: only in split view, and chosen before the command.
    trigger({{QStringLiteral("name"), QStringLiteral("go_home")}, {QStringLiteral("pane"), QStringLiteral("right")}}, &error);
    QVERIFY(error);
    QCOMPARE(window.panes, QList<int>{1});
    trigger({{QStringLiteral("name"), QStringLiteral("go_home")}, {QStringLiteral("pane"), QStringLiteral("middle")}}, &error);
    QVERIFY(error);
    window.split = true;
    trigger({{QStringLiteral("name"), QStringLiteral("go_home")}, {QStringLiteral("pane"), QStringLiteral("left")}}, &error);
    QVERIFY(!error);
    QCOMPARE(window.panes, (QList<int>{1, 0}));
    QCOMPARE(window.triggered.count(QStringLiteral("go_home")), 2);
}

void WhaleAiMcpServerTest::windowTools()
{
    WhaleAiMcpServer server;
    QStringList called;
    auto make = [&called](const QString &name, const QString &notice) {
        WhaleAiWindowTool tool;
        tool.name = name;
        tool.title = name;
        tool.description = QStringLiteral("A tool");
        tool.call = [&called, name, notice](const QJsonObject &arguments, bool *error, QString *text) {
            called.append(name);
            if (arguments.contains(QLatin1String("fail"))) {
                *error = true;
                return QJsonObject();
            }
            *text = notice;
            return QJsonObject{{QStringLiteral("done"), name}};
        };
        return tool;
    };
    WhaleAiViewActions actions;
    // Only the names the server knows are offered: they are answered without a click.
    actions.windowTools = {make(QStringLiteral("set_split_ratio"), QStringLiteral("Divided.")), make(QStringLiteral("delete_everything"), QString())};
    server.setViewActions(actions);
    const QJsonArray tools = request(server, QStringLiteral("tools/list")).value(QLatin1String("result")).toObject().value(QLatin1String("tools")).toArray();
    QStringList names;
    for (const QJsonValue &tool : tools) {
        names.append(tool.toObject().value(QLatin1String("name")).toString());
    }
    QVERIFY(names.contains(QStringLiteral("set_split_ratio")));
    QVERIFY(!names.contains(QStringLiteral("delete_everything")));
    QCOMPARE(request(server, QStringLiteral("tools/call"), {{QStringLiteral("name"), QStringLiteral("delete_everything")}})
                 .value(QLatin1String("error"))
                 .toObject()
                 .value(QLatin1String("code"))
                 .toInt(),
             -32602);
    QVERIFY(called.isEmpty());

    QSignalSpy used(&server, &WhaleAiMcpServer::windowToolUsed);
    bool error = false;
    QJsonObject result = toolResult(server, QStringLiteral("set_split_ratio"), {}, &error);
    QVERIFY(!error);
    QCOMPARE(result.value(QLatin1String("done")).toString(), QStringLiteral("set_split_ratio"));
    QCOMPARE(used.count(), 1);
    QCOMPARE(used.first().first().toString(), QStringLiteral("Divided."));
    // A failure without its own message still says something; no transcript line.
    result = toolResult(server, QStringLiteral("set_split_ratio"), {{QStringLiteral("fail"), true}}, &error);
    QVERIFY(error);
    QVERIFY(!result.value(QLatin1String("error")).toString().isEmpty());
    QCOMPARE(used.count(), 1);

    // An image (CV3, tool_screenshot) comes as an image content block first, the rest as text.
    WhaleAiWindowTool screenshot;
    screenshot.name = QStringLiteral("tool_screenshot");
    screenshot.title = screenshot.name;
    screenshot.description = QStringLiteral("A tool");
    screenshot.readOnly = true;
    screenshot.call = [](const QJsonObject &, bool *, QString *) {
        return QJsonObject{{QStringLiteral("width"), 2},
                           {QStringLiteral("_mcpImage"),
                            QJsonObject{{QStringLiteral("data"), QStringLiteral("iVBORw0K")}, {QStringLiteral("mimeType"), QStringLiteral("image/png")}}}};
    };
    actions.windowTools = {screenshot};
    server.setViewActions(actions);
    const QJsonObject image =
        request(server, QStringLiteral("tools/call"), {{QStringLiteral("name"), QStringLiteral("tool_screenshot")}}).value(QLatin1String("result")).toObject();
    const QJsonArray content = image.value(QLatin1String("content")).toArray();
    QCOMPARE(content.size(), 2);
    QCOMPARE(content.at(0).toObject().value(QLatin1String("type")).toString(), QStringLiteral("image"));
    QCOMPARE(content.at(0).toObject().value(QLatin1String("data")).toString(), QStringLiteral("iVBORw0K"));
    QCOMPARE(content.at(1).toObject().value(QLatin1String("type")).toString(), QStringLiteral("text"));
    QVERIFY(!image.value(QLatin1String("structuredContent")).toObject().contains(QLatin1String("_mcpImage")));
    QCOMPARE(image.value(QLatin1String("structuredContent")).toObject().value(QLatin1String("width")).toInt(), 2);
}

namespace
{
using Orcinus::AiToolCall;
using Orcinus::AiToolInfo;

/** A plugin with the tools "p__read" (answers at once), "p__change" (answers when told) and "p__never". */
struct FakePlugin {
    QList<QPointer<AiToolCall>> calls;
    bool answerAtOnce = true;
    AiToolInfo::Permission changePermission = AiToolInfo::Permission::Allowed;

    QList<WhaleAiPluginTool> tools()
    {
        AiToolInfo read(QStringLiteral("read"), QStringLiteral("Read It"), QStringLiteral("Reads."), AiToolInfo::Kind::Read);
        read.setProperties({{QStringLiteral("path"), QJsonObject{{QStringLiteral("type"), QStringLiteral("string")}}},
                            {QStringLiteral("count"), QJsonObject{{QStringLiteral("type"), QStringLiteral("integer")}}},
                            {QStringLiteral("all"), QJsonObject{{QStringLiteral("type"), QStringLiteral("boolean")}}}});
        read.setRequired({QStringLiteral("path")});
        AiToolInfo change(QStringLiteral("change"), QStringLiteral("Change It"), QStringLiteral("Changes."), AiToolInfo::Kind::Remote);
        AiToolInfo never(QStringLiteral("never"), QStringLiteral("Never"), QStringLiteral("Never offered."), AiToolInfo::Kind::LocalChange);
        auto start = [this](AiToolCall *call) {
            calls.append(call);
            if (answerAtOnce) {
                call->finish({{QStringLiteral("tool"), call->toolId()}, {QStringLiteral("arguments"), call->arguments()}}, QStringLiteral("Done it"));
            }
            return true;
        };
        return {{QStringLiteral("p__read"), QStringLiteral("p"), QStringLiteral("Plug"), read, AiToolInfo::Permission::Allowed, start},
                {QStringLiteral("p__change"), QStringLiteral("p"), QStringLiteral("Plug"), change, changePermission, start},
                {QStringLiteral("p__never"), QStringLiteral("p"), QStringLiteral("Plug"), never, AiToolInfo::Permission::Denied, start}};
    }

    WhaleAiViewActions viewActions()
    {
        WhaleAiViewActions actions;
        actions.pluginTools = [this] {
            return tools();
        };
        return actions;
    }
};

QJsonObject callMessage(const QString &tool, const QJsonObject &arguments, int id = 7)
{
    return {{QStringLiteral("jsonrpc"), QStringLiteral("2.0")},
            {QStringLiteral("id"), id},
            {QStringLiteral("method"), QStringLiteral("tools/call")},
            {QStringLiteral("params"), QJsonObject{{QStringLiteral("name"), tool}, {QStringLiteral("arguments"), arguments}}}};
}
}

void WhaleAiMcpServerTest::pluginTools()
{
    WhaleAiMcpServer server;
    FakePlugin plugin;
    server.setViewActions(plugin.viewActions());

    // Listed, except the denied one, with the plugin named and the kind in the annotations.
    const QJsonArray tools = request(server, QStringLiteral("tools/list")).value(QLatin1String("result")).toObject().value(QLatin1String("tools")).toArray();
    QHash<QString, QJsonObject> byName;
    for (const QJsonValue &tool : tools) {
        byName.insert(tool.toObject().value(QLatin1String("name")).toString(), tool.toObject());
    }
    QVERIFY(byName.contains(QStringLiteral("p__read")));
    QVERIFY(byName.contains(QStringLiteral("p__change")));
    QVERIFY(!byName.contains(QStringLiteral("p__never")));
    const QJsonObject read = byName.value(QStringLiteral("p__read"));
    QVERIFY(read.value(QLatin1String("description")).toString().contains(QLatin1String("\"Plug\"")));
    QCOMPARE(read.value(QLatin1String("annotations")).toObject().value(QLatin1String("readOnlyHint")), QJsonValue(true));
    const QJsonObject change = byName.value(QStringLiteral("p__change")).value(QLatin1String("annotations")).toObject();
    QCOMPARE(change.value(QLatin1String("readOnlyHint")), QJsonValue(false));
    QCOMPARE(change.value(QLatin1String("openWorldHint")), QJsonValue(true));
    QCOMPARE(read.value(QLatin1String("inputSchema")).toObject().value(QLatin1String("required")).toArray(), QJsonArray{QStringLiteral("path")});
    // The order is in the schema; serialize() takes it out again.
    QVERIFY(WhaleAiMcpServer::unorderedSchemas(tools).isEmpty());

    // A call answered at once comes later all the same, through the callback.
    QSignalSpy used(&server, &WhaleAiMcpServer::pluginToolUsed);
    QList<QJsonObject> answers;
    auto later = [&answers](const QJsonObject &answer) {
        answers.append(answer);
    };
    QVERIFY(server.handle(callMessage(QStringLiteral("p__read"), {{QStringLiteral("path"), QStringLiteral("/x")}}), later).isEmpty());
    QCOMPARE(answers.size(), 1);
    QCOMPARE(answers.first().value(QLatin1String("id")).toInt(), 7);
    const QJsonObject result = answers.first().value(QLatin1String("result")).toObject();
    QCOMPARE(result.value(QLatin1String("isError")), QJsonValue(false));
    QCOMPARE(result.value(QLatin1String("structuredContent")).toObject().value(QLatin1String("tool")).toString(), QStringLiteral("read"));
    QCOMPARE(used.size(), 1);
    QCOMPARE(used.first().at(3).toString(), QStringLiteral("Done it"));
    QCOMPARE(server.pendingCalls(), 0);

    // Denied and unknown ones are unknown; without a way to answer later, refused.
    QCOMPARE(server.handle(callMessage(QStringLiteral("p__never"), {}), later).value(QLatin1String("error")).toObject().value(QLatin1String("code")).toInt(),
             -32602);
    QCOMPARE(server.handle(callMessage(QStringLiteral("p__nothing"), {}), later).value(QLatin1String("error")).toObject().value(QLatin1String("code")).toInt(),
             -32602);
    QCOMPARE(server.handle(callMessage(QStringLiteral("p__read"), {{QStringLiteral("path"), QStringLiteral("/x")}}))
                 .value(QLatin1String("result"))
                 .toObject()
                 .value(QLatin1String("isError")),
             QJsonValue(true));
    QCOMPARE(plugin.calls.size(), 1);

    // An answer that comes later.
    plugin.answerAtOnce = false;
    QVERIFY(server.handle(callMessage(QStringLiteral("p__change"), {}, 8), later).isEmpty());
    QCOMPARE(answers.size(), 1);
    QCOMPARE(server.pendingCalls(), 1);
    QVERIFY(plugin.calls.last());
    plugin.calls.last()->fail(QStringLiteral("No remote."));
    QCOMPARE(answers.size(), 2);
    QCOMPARE(answers.last().value(QLatin1String("id")).toInt(), 8);
    QCOMPARE(answers.last().value(QLatin1String("result")).toObject().value(QLatin1String("isError")), QJsonValue(true));
    QCOMPARE(server.pendingCalls(), 0);
    // The call is deleted afterwards.
    QTRY_VERIFY(!plugin.calls.last());

    QVERIFY(WhaleAiMcpServer::isPluginToolName(QStringLiteral("orcinus_git__status")));
    QVERIFY(!WhaleAiMcpServer::isPluginToolName(QStringLiteral("get_location")));
    QVERIFY(!WhaleAiMcpServer::isPluginToolName(QStringLiteral("Bad__x")));
    QVERIFY(!WhaleAiMcpServer::isPluginToolName(QStringLiteral("p__") + QString(60, QLatin1Char('x'))));
}

void WhaleAiMcpServerTest::pluginToolArguments()
{
    AiToolInfo info(QStringLiteral("t"), QStringLiteral("T"), {}, AiToolInfo::Kind::Read);
    info.setProperties({{QStringLiteral("path"), QJsonObject{{QStringLiteral("type"), QStringLiteral("string")}}},
                        {QStringLiteral("count"), QJsonObject{{QStringLiteral("type"), QStringLiteral("integer")}}},
                        {QStringLiteral("files"), QJsonObject{{QStringLiteral("type"), QStringLiteral("array")}}},
                        {QStringLiteral("any"), QJsonObject()}});
    info.setRequired({QStringLiteral("path")});
    auto check = [&info](const QJsonObject &arguments) {
        return WhaleAiMcpServer::checkArguments(info, arguments);
    };
    QVERIFY(check({{QStringLiteral("path"), QStringLiteral("/a")}}).isEmpty());
    QVERIFY(check({{QStringLiteral("path"), QStringLiteral("/a")},
                   {QStringLiteral("count"), 3},
                   {QStringLiteral("files"), QJsonArray()},
                   {QStringLiteral("any"), true}})
                .isEmpty());
    QVERIFY(check({}).contains(QLatin1String("required")));
    QVERIFY(check({{QStringLiteral("path"), QJsonValue::Null}}).contains(QLatin1String("required")));
    QVERIFY(check({{QStringLiteral("path"), 1}}).contains(QLatin1String("string")));
    QVERIFY(check({{QStringLiteral("path"), QStringLiteral("/a")}, {QStringLiteral("count"), 1.5}}).contains(QLatin1String("integer")));
    QVERIFY(check({{QStringLiteral("path"), QStringLiteral("/a")}, {QStringLiteral("files"), QStringLiteral("x")}}).contains(QLatin1String("array")));
    QVERIFY(check({{QStringLiteral("path"), QStringLiteral("/a")}, {QStringLiteral("other"), 1}}).contains(QLatin1String("no argument")));

    // Wrong arguments never reach the plugin.
    WhaleAiMcpServer server;
    FakePlugin plugin;
    server.setViewActions(plugin.viewActions());
    QJsonObject answer;
    server.handle(callMessage(QStringLiteral("p__read"), {{QStringLiteral("count"), 2}}), [&answer](const QJsonObject &a) {
        answer = a;
    });
    QCOMPARE(answer.value(QLatin1String("result")).toObject().value(QLatin1String("isError")), QJsonValue(true));
    QVERIFY(plugin.calls.isEmpty());
}

void WhaleAiMcpServerTest::pluginToolConfirm()
{
    WhaleAiMcpServer server;
    FakePlugin plugin;
    plugin.changePermission = AiToolInfo::Permission::Ask;
    QList<QJsonObject> answers;
    auto later = [&answers](const QJsonObject &answer) {
        answers.append(answer);
    };

    // Without a way to ask: refused, the plugin is not called.
    server.setViewActions(plugin.viewActions());
    server.handle(callMessage(QStringLiteral("p__change"), {}), later);
    QCOMPARE(answers.size(), 1);
    QCOMPARE(answers.last().value(QLatin1String("result")).toObject().value(QLatin1String("isError")), QJsonValue(true));
    QVERIFY(plugin.calls.isEmpty());
    const QJsonArray tools = request(server, QStringLiteral("tools/list")).value(QLatin1String("result")).toObject().value(QLatin1String("tools")).toArray();
    for (const QJsonValue &tool : tools) {
        if (tool.toObject().value(QLatin1String("name")).toString() == QLatin1String("p__change")) {
            QVERIFY(tool.toObject().value(QLatin1String("description")).toString().contains(QLatin1String("confirms")));
        }
    }

    // The user is asked; the plugin runs only after "yes".
    QList<std::function<void(bool)>> questions;
    WhaleAiViewActions actions = plugin.viewActions();
    actions.confirm = [&questions](const WhaleAiPluginTool &tool, const QJsonObject &, const std::function<void(bool)> &answer) -> std::function<void()> {
        if (tool.name != QLatin1String("p__change")) {
            qWarning() << "asked about" << tool.name;
        }
        questions.append(answer);
        return {};
    };
    server.setViewActions(actions);
    server.handle(callMessage(QStringLiteral("p__change"), {}, 10), later);
    QCOMPARE(questions.size(), 1);
    QVERIFY(plugin.calls.isEmpty());
    QCOMPARE(server.pendingCalls(), 1);
    questions.last()(true);
    QCOMPARE(plugin.calls.size(), 1);
    QCOMPARE(answers.size(), 2);
    QCOMPARE(answers.last().value(QLatin1String("result")).toObject().value(QLatin1String("isError")), QJsonValue(false));
    // A second answer to the same question does nothing.
    questions.last()(true);
    QCOMPARE(plugin.calls.size(), 1);

    // "No": an error that tells the agent not to try again.
    server.handle(callMessage(QStringLiteral("p__change"), {}, 11), later);
    questions.last()(false);
    QCOMPARE(plugin.calls.size(), 1);
    QCOMPARE(answers.size(), 3);
    QVERIFY(answers.last()
                .value(QLatin1String("result"))
                .toObject()
                .value(QLatin1String("structuredContent"))
                .toObject()
                .value(QLatin1String("error"))
                .toString()
                .contains(QLatin1String("declined")));
    QCOMPARE(server.pendingCalls(), 0);

    // Reading tools are not asked about.
    server.handle(callMessage(QStringLiteral("p__read"), {{QStringLiteral("path"), QStringLiteral("/")}}, 12), later);
    QCOMPARE(questions.size(), 2);
    QCOMPARE(plugin.calls.size(), 2);
}

void WhaleAiMcpServerTest::pluginToolCancel()
{
    auto server = std::make_unique<WhaleAiMcpServer>();
    FakePlugin plugin;
    plugin.answerAtOnce = false;
    server->setViewActions(plugin.viewActions());
    QList<QJsonObject> answers;
    auto later = [&answers](const QJsonObject &answer) {
        answers.append(answer);
    };

    // The agent gives it up: the plugin hears it, no answer goes out.
    server->handle(callMessage(QStringLiteral("p__change"), {}, 20), later);
    QVERIFY(plugin.calls.last());
    QSignalSpy cancelled(plugin.calls.last().data(), &AiToolCall::cancelled);
    server->handle({{QStringLiteral("jsonrpc"), QStringLiteral("2.0")},
                    {QStringLiteral("method"), QStringLiteral("notifications/cancelled")},
                    {QStringLiteral("params"), QJsonObject{{QStringLiteral("requestId"), 20}}}});
    QCOMPARE(cancelled.size(), 1);
    QCOMPARE(server->pendingCalls(), 0);
    plugin.calls.last()->finish({});
    QVERIFY(answers.isEmpty());

    // Waiting for the user: the question's answer comes too late.
    plugin.changePermission = AiToolInfo::Permission::Ask;
    std::function<void(bool)> question;
    int withdrawn = 0;
    WhaleAiViewActions actions = plugin.viewActions();
    actions.confirm = [&question,
                       &withdrawn](const WhaleAiPluginTool &, const QJsonObject &, const std::function<void(bool)> &answer) -> std::function<void()> {
        question = answer;
        return [&withdrawn] {
            ++withdrawn;
        };
    };
    server->setViewActions(actions);
    server->handle(callMessage(QStringLiteral("p__change"), {}, 21), later);
    server->cancelPendingCalls();
    // The question is taken back, and a late answer does nothing.
    QCOMPARE(withdrawn, 1);
    question(true);
    QCOMPARE(plugin.calls.size(), 1);
    QVERIFY(answers.isEmpty());

    // The server goes (end of the conversation): running calls are cancelled.
    plugin.changePermission = AiToolInfo::Permission::Allowed;
    server->setViewActions(plugin.viewActions());
    server->handle(callMessage(QStringLiteral("p__change"), {}, 22), later);
    QSignalSpy gone(plugin.calls.last().data(), &AiToolCall::cancelled);
    server.reset();
    QCOMPARE(gone.size(), 1);
    QVERIFY(answers.isEmpty());
    // An answer after that has nowhere to go and does not crash: the call was deleted with the server.
    QTRY_VERIFY(!plugin.calls.last());
}

void WhaleAiMcpServerTest::ownTool()
{
    // As the agents of AI6b ask.
    WhaleAcpToolCall claude;
    claude.title = QStringLiteral("mcp__orcinus__set_location");
    claude.kind = QStringLiteral("other");
    claude.meta = QJsonObject{{QStringLiteral("claudeCode"),
                               QJsonObject{{QStringLiteral("toolName"), QStringLiteral("mcp__orcinus__set_location")},
                                           {QStringLiteral("mcpServer"), QJsonObject{{QStringLiteral("name"), QStringLiteral("orcinus")}}}}}};
    QCOMPARE(WhaleAiMcpServer::ownTool(claude), QStringLiteral("set_location"));
    // Tools of plugins (#35, P4): Orcinus asks itself where the user wants it.
    WhaleAcpToolCall plugin = claude;
    plugin.meta = QJsonObject{{QStringLiteral("claudeCode"),
                               QJsonObject{{QStringLiteral("toolName"), QStringLiteral("mcp__orcinus__orcinus_git__push")},
                                           {QStringLiteral("mcpServer"), QJsonObject{{QStringLiteral("name"), QStringLiteral("orcinus")}}}}}};
    QCOMPARE(WhaleAiMcpServer::ownTool(plugin), QStringLiteral("orcinus_git__push"));
    WhaleAcpToolCall codex;
    codex.title = QStringLiteral("mcp.orcinus.get_selection");
    codex.kind = QStringLiteral("execute");
    codex.rawInput = QJsonObject{{QStringLiteral("server"), QStringLiteral("orcinus")}, {QStringLiteral("tool"), QStringLiteral("get_selection")}};
    QCOMPARE(WhaleAiMcpServer::ownTool(codex), QStringLiteral("get_selection"));
    WhaleAcpToolCall opencode;
    opencode.title = QStringLiteral("orcinus_select_items");
    opencode.kind = QStringLiteral("other");
    QCOMPARE(WhaleAiMcpServer::ownTool(opencode), QStringLiteral("select_items"));
    opencode.title = QStringLiteral("orcinus_trigger_action");
    QCOMPARE(WhaleAiMcpServer::ownTool(opencode), QStringLiteral("trigger_action"));
    opencode.title = QStringLiteral("orcinus_open_in_viewer");
    QCOMPARE(WhaleAiMcpServer::ownTool(opencode), QStringLiteral("open_in_viewer"));
    opencode.title = QStringLiteral("orcinus_select_items");

    // Not ours: another server, an unknown tool, a command titled like ours, files named.
    WhaleAcpToolCall other = claude;
    other.meta = QJsonObject{{QStringLiteral("claudeCode"),
                              QJsonObject{{QStringLiteral("toolName"), QStringLiteral("mcp__orcinus__set_location")},
                                          {QStringLiteral("mcpServer"), QJsonObject{{QStringLiteral("name"), QStringLiteral("other")}}}}}};
    other.title = QStringLiteral("Bash");
    QVERIFY(WhaleAiMcpServer::ownTool(other).isEmpty());
    WhaleAcpToolCall unknown = codex;
    unknown.rawInput = QJsonObject{{QStringLiteral("server"), QStringLiteral("orcinus")}, {QStringLiteral("tool"), QStringLiteral("delete_all")}};
    QVERIFY(WhaleAiMcpServer::ownTool(unknown).isEmpty());
    WhaleAcpToolCall spoof = opencode;
    spoof.kind = QStringLiteral("execute");
    QVERIFY(WhaleAiMcpServer::ownTool(spoof).isEmpty());
    WhaleAcpToolCall files = opencode;
    files.locations = {QStringLiteral("/home/u/file")};
    QVERIFY(WhaleAiMcpServer::ownTool(files).isEmpty());
    WhaleAcpToolCall titleOnly;
    titleOnly.title = QStringLiteral("mcp__orcinus__get_location");
    QVERIFY(WhaleAiMcpServer::ownTool(titleOnly).isEmpty());
}

void WhaleAiMcpServerTest::socketFolder()
{
    QString socket;
    {
        WhaleAiMcpServer server;
        QVERIFY(server.socketPath().isEmpty());
        QVERIFY2(server.listen(), qPrintable(server.errorString()));
        socket = server.socketPath();
        QVERIFY(socket.startsWith(QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation) + QStringLiteral("/orcinus-ai/c-")));
        const QFileInfo folder(QFileInfo(socket).absolutePath());
        QCOMPARE(folder.permissions() & (QFileDevice::ReadGroup | QFileDevice::ReadOther | QFileDevice::WriteGroup | QFileDevice::WriteOther),
                 QFileDevice::Permissions());
        QCOMPARE(QFileInfo(folder.absolutePath()).permissions() & (QFileDevice::ReadOther | QFileDevice::ExeOther), QFileDevice::Permissions());
        QVERIFY(server.token().size() >= 32);
        const WhaleAcpMcpServer mcp = server.mcpServer(QStringLiteral("/x/orcinus-mcp"));
        QCOMPARE(mcp.name, QStringLiteral("orcinus"));
        QCOMPARE(mcp.arguments, (QStringList{QStringLiteral("--socket"), socket, QStringLiteral("--token"), server.token()}));
    }
    // Gone with the server.
    QVERIFY(!QFileInfo::exists(QFileInfo(socket).absolutePath()));
}

void WhaleAiMcpServerTest::relay()
{
    const QString relay = QStringLiteral(WHALE_MCP_RELAY);
    WhaleAiMcpServer server;
    QVERIFY(server.listen());
    server.setContextProvider([] {
        return WhaleAiContext{QStringLiteral("/w"), {}, {}, {}};
    });
    QProcess process;
    process.start(relay, server.mcpServer(relay).arguments);
    QVERIFY(process.waitForStarted());
    process.write(R"({"jsonrpc":"2.0","id":1,"method":"initialize","params":{"protocolVersion":"2025-06-18"}})"
                  "\n"
                  R"({"jsonrpc":"2.0","method":"notifications/initialized"})"
                  "\n"
                  R"({"jsonrpc":"2.0","id":2,"method":"tools/call","params":{"name":"get_location"}})"
                  "\n");
    QStringList lines;
    QVERIFY(QTest::qWaitFor(
        [&] {
            while (process.canReadLine()) {
                lines.append(QString::fromUtf8(process.readLine()).trimmed());
            }
            return lines.size() >= 2;
        },
        5000));
    QCOMPARE(QJsonDocument::fromJson(lines.at(0).toUtf8()).object().value(QLatin1String("id")).toInt(), 1);
    const QJsonObject call = QJsonDocument::fromJson(lines.at(1).toUtf8()).object();
    QCOMPARE(call.value(QLatin1String("id")).toInt(), 2);
    QCOMPARE(call.value(QLatin1String("result")).toObject().value(QLatin1String("structuredContent")).toObject().value(QLatin1String("folder")).toString(),
             QStringLiteral("/w"));
    // The agent closes stdin: the relay ends.
    process.closeWriteChannel();
    QVERIFY(QTest::qWaitFor(
        [&] {
            return process.state() == QProcess::NotRunning;
        },
        5000));
    QCOMPARE(process.exitCode(), 0);

    // No Orcinus behind the socket: it says so and ends.
    QProcess lost;
    lost.start(relay, {QStringLiteral("--socket"), QStringLiteral("/nonexistent/mcp"), QStringLiteral("--token"), QStringLiteral("t")});
    QVERIFY(lost.waitForFinished(5000));
    QCOMPARE(lost.exitCode(), 1);
    QVERIFY(lost.readAllStandardError().contains("cannot reach Orcinus"));
}

void WhaleAiMcpServerTest::wrongToken()
{
    WhaleAiMcpServer server;
    QVERIFY(server.listen());
    QLocalSocket socket;
    socket.connectToServer(server.socketPath());
    QVERIFY(socket.waitForConnected(2000));
    socket.write(
        "not-the-token\n"
        R"({"jsonrpc":"2.0","id":1,"method":"tools/call","params":{"name":"get_location"}})"
        "\n");
    QTRY_COMPARE(socket.state(), QLocalSocket::UnconnectedState);
    QVERIFY(socket.readAll().isEmpty());

    // The right one, then a broken message: an error, and the connection stays.
    QLocalSocket good;
    good.connectToServer(server.socketPath());
    QVERIFY(good.waitForConnected(2000));
    good.write(server.token().toLatin1() + "\n{broken\n" R"({"jsonrpc":"2.0","id":2,"method":"ping"})" "\n");
    QStringList lines;
    QVERIFY(QTest::qWaitFor(
        [&] {
            while (good.canReadLine()) {
                lines.append(QString::fromUtf8(good.readLine()).trimmed());
            }
            return lines.size() >= 2;
        },
        5000));
    QCOMPARE(QJsonDocument::fromJson(lines.at(0).toUtf8()).object().value(QLatin1String("error")).toObject().value(QLatin1String("code")).toInt(), -32700);
    QCOMPARE(QJsonDocument::fromJson(lines.at(1).toUtf8()).object().value(QLatin1String("id")).toInt(), 2);
}

void WhaleAiMcpServerTest::tooLong()
{
    WhaleAiMcpServer server;
    QVERIFY(server.listen());
    QLocalSocket socket;
    socket.connectToServer(server.socketPath());
    QVERIFY(socket.waitForConnected(2000));
    socket.write(server.token().toLatin1() + "\n");
    // A line without end, longer than any message: the connection ends.
    socket.write(QByteArray(2 * 1024 * 1024, 'x'));
    QTRY_COMPARE_WITH_TIMEOUT(socket.state(), QLocalSocket::UnconnectedState, 10000);
}

void WhaleAiMcpServerTest::leftovers()
{
    // The folder of an Orcinus that crashed: a socket nobody listens on.
    const QString base = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation) + QStringLiteral("/orcinus-ai");
    QVERIFY(QDir().mkpath(base));
    const QString dead = base + QStringLiteral("/c-testdead");
    QVERIFY(QDir().mkpath(dead));
    const QByteArray path = QFile::encodeName(dead + QStringLiteral("/mcp"));
    const int fd = ::socket(AF_UNIX, SOCK_STREAM, 0);
    sockaddr_un address{};
    address.sun_family = AF_UNIX;
    std::memcpy(address.sun_path, path.constData(), path.size() + 1);
    QCOMPARE(::bind(fd, reinterpret_cast<const sockaddr *>(&address), sizeof(address)), 0);
    ::close(fd);
    QVERIFY(QFileInfo::exists(dead + QStringLiteral("/mcp")));

    // A living one stays.
    WhaleAiMcpServer living;
    QVERIFY(living.listen());
    QVERIFY(!QFileInfo::exists(dead));

    WhaleAiMcpServer another;
    QVERIFY(another.listen());
    QVERIFY(QFileInfo::exists(living.socketPath()));
}

QTEST_GUILESS_MAIN(WhaleAiMcpServerTest)

#include "whaleaimcpservertest.moc"
