/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "whaleaimcpserver.h"

#include "whaleaidebug.h"

#include <KLocalizedString>

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLocalServer>
#include <QLocalSocket>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTemporaryDir>

#include <algorithm>
#include <cmath>
#include <optional>

namespace
{
/** A message longer than this ends the connection: no tool call needs it. */
constexpr qsizetype MaxLine = 1024 * 1024;

const QStringList &protocolVersions()
{
    // Newest first; an agent asking for another one gets the newest.
    static const QStringList versions{QStringLiteral("2025-06-18"), QStringLiteral("2025-03-26"), QStringLiteral("2024-11-05")};
    return versions;
}

QString baseFolder()
{
    return QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation) + QStringLiteral("/orcinus-ai");
}

/** Removes the folders of conversations whose Orcinus is gone (a crash leaves them behind). */
void removeLeftovers(const QString &base)
{
    const QFileInfoList folders = QDir(base).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QFileInfo &folder : folders) {
        const QString socketPath = folder.absoluteFilePath() + QStringLiteral("/mcp");
        if (!QFileInfo::exists(socketPath)) {
            // Being set up, or not ours.
            continue;
        }
        QLocalSocket probe;
        probe.connectToServer(socketPath);
        if (!probe.waitForConnected(200) && probe.error() == QLocalSocket::ConnectionRefusedError) {
            QDir(folder.absoluteFilePath()).removeRecursively();
        }
    }
}

QByteArray scalarJson(const QJsonValue &value)
{
    // QJsonDocument only writes arrays and objects; strip the brackets of a one-element array.
    const QByteArray array = QJsonDocument(QJsonArray{value}).toJson(QJsonDocument::Compact);
    return array.mid(1, array.size() - 2);
}

void writeJson(const QJsonValue &value, QByteArray &out)
{
    if (value.isArray()) {
        out += '[';
        const QJsonArray array = value.toArray();
        for (qsizetype i = 0; i < array.size(); ++i) {
            if (i > 0) {
                out += ',';
            }
            writeJson(array.at(i), out);
        }
        out += ']';
        return;
    }
    if (!value.isObject()) {
        out += scalarJson(value);
        return;
    }
    const QJsonObject object = value.toObject();
    const QString orderKey = WhaleAiMcpServer::propertyOrderKey();
    QStringList order;
    for (const QJsonValue &name : object.value(orderKey).toArray()) {
        order.append(name.toString());
    }
    out += '{';
    bool first = true;
    for (auto it = object.constBegin(); it != object.constEnd(); ++it) {
        if (it.key() == orderKey) {
            continue;
        }
        if (!first) {
            out += ',';
        }
        first = false;
        out += scalarJson(it.key()) + ':';
        if (it.key() != QLatin1String("properties") || order.isEmpty() || !it.value().isObject()) {
            writeJson(it.value(), out);
            continue;
        }
        // The listed properties first, in their order, then any others (sorted).
        const QJsonObject properties = it.value().toObject();
        QStringList names;
        for (const QString &name : std::as_const(order)) {
            if (properties.contains(name) && !names.contains(name)) {
                names.append(name);
            }
        }
        for (auto property = properties.constBegin(); property != properties.constEnd(); ++property) {
            if (!names.contains(property.key())) {
                names.append(property.key());
            }
        }
        out += '{';
        for (qsizetype i = 0; i < names.size(); ++i) {
            if (i > 0) {
                out += ',';
            }
            out += scalarJson(names.at(i)) + ':';
            writeJson(properties.value(names.at(i)), out);
        }
        out += '}';
    }
    out += '}';
}

QJsonObject response(const QJsonValue &id, const QJsonObject &result)
{
    return {{QStringLiteral("jsonrpc"), QStringLiteral("2.0")}, {QStringLiteral("id"), id}, {QStringLiteral("result"), result}};
}

QJsonObject errorResponse(const QJsonValue &id, int code, const QString &message)
{
    return {{QStringLiteral("jsonrpc"), QStringLiteral("2.0")},
            {QStringLiteral("id"), id},
            {QStringLiteral("error"), QJsonObject{{QStringLiteral("code"), code}, {QStringLiteral("message"), message}}}};
}

QJsonObject tool(const QString &name,
                 const QString &title,
                 const QString &description,
                 bool readOnly,
                 const QJsonObject &properties = {},
                 const QStringList &required = {},
                 const QStringList &order = {})
{
    QJsonObject schema{{QStringLiteral("type"), QStringLiteral("object")}, {QStringLiteral("properties"), properties}};
    if (!required.isEmpty()) {
        schema.insert(QStringLiteral("required"), QJsonArray::fromStringList(required));
    }
    if (!order.isEmpty()) {
        schema.insert(WhaleAiMcpServer::propertyOrderKey(), QJsonArray::fromStringList(order));
    }
    QJsonObject annotations{{QStringLiteral("readOnlyHint"), readOnly}, {QStringLiteral("openWorldHint"), false}};
    if (!readOnly) {
        // It changes what the user sees, never a file.
        annotations.insert(QStringLiteral("destructiveHint"), false);
        annotations.insert(QStringLiteral("idempotentHint"), true);
    }
    return {{QStringLiteral("name"), name},
            {QStringLiteral("title"), title},
            {QStringLiteral("description"), description},
            {QStringLiteral("inputSchema"), schema},
            {QStringLiteral("annotations"), annotations}};
}

const QStringList &toolNames()
{
    static const QStringList names{QStringLiteral("get_location"),
                                   QStringLiteral("get_selection"),
                                   QStringLiteral("set_location"),
                                   QStringLiteral("select_items"),
                                   QStringLiteral("list_actions"),
                                   QStringLiteral("trigger_action")};
    return names;
}

QJsonObject toolError(const QString &message)
{
    return {{QStringLiteral("error"), message}};
}

QJsonArray tools()
{
    // Texts for the agent, not for the user: not translated.
    return {
        tool(QStringLiteral("get_location"),
             QStringLiteral("Get the folder shown in Orcinus"),
             QStringLiteral("Returns the folder the user has open in the active view of the Orcinus file manager, and in split view the "
                            "folder of the other view and which one is active (left or right)."),
             true),
        tool(QStringLiteral("get_selection"),
             QStringLiteral("Get the items selected in Orcinus"),
             QStringLiteral("Returns the paths of the files and folders the user has selected in the active view of the Orcinus file manager "
                            "(at most %1).")
                 .arg(WhaleAiMcpServer::MaxSelection),
             true),
        tool(
            QStringLiteral("set_location"),
            QStringLiteral("Open a folder in Orcinus"),
            QStringLiteral("Opens a folder in the active view of the Orcinus file manager, to show the user a result. It changes only what the "
                           "user sees, no file."),
            false,
            {{QStringLiteral("path"),
              QJsonObject{{QStringLiteral("type"), QStringLiteral("string")}, {QStringLiteral("description"), QStringLiteral("Absolute path of the folder")}}}},
            {QStringLiteral("path")}),
        tool(QStringLiteral("select_items"),
             QStringLiteral("Select items in Orcinus"),
             QStringLiteral("Selects files and folders in the folder open in the active view of the Orcinus file manager (see get_location), "
                            "instead of what was selected, to show the user a result. It changes only what the user sees, no file. "
                            "Items hidden in the view cannot be selected. At most %1.")
                 .arg(WhaleAiMcpServer::MaxSelection),
             false,
             {{QStringLiteral("items"),
               QJsonObject{{QStringLiteral("type"), QStringLiteral("array")},
                           {QStringLiteral("items"), QJsonObject{{QStringLiteral("type"), QStringLiteral("string")}}},
                           {QStringLiteral("description"), QStringLiteral("Names in that folder, or absolute paths of items directly in it")}}}},
             {QStringLiteral("items")}),
        tool(QStringLiteral("list_actions"),
             QStringLiteral("List the commands of Orcinus"),
             QStringLiteral("Lists the commands of the Orcinus window the user is chatting from (menus and toolbars): view modes, sorting, "
                            "grouping, columns, panels, split view, tabs, zoom, hidden files, profiles, ... with their state. Use "
                            "trigger_action to run one. Commands that change files, start other programs, change rights or open dialogs "
                            "are not offered: use your own tools for files, and ask the user for the rest."),
             true,
             {{QStringLiteral("filter"),
               QJsonObject{{QStringLiteral("type"), QStringLiteral("string")},
                           {QStringLiteral("description"),
                            QStringLiteral("Optional words that must all appear in the name, text, menu or tooltip (any case), e.g. "
                                           "\"sort\" or \"view mode\"")}}}}),
        [] {
            QJsonObject trigger = tool(
                QStringLiteral("trigger_action"),
                QStringLiteral("Run a command of Orcinus"),
                QStringLiteral("Runs a command of the Orcinus window, as if the user chose it in a menu (names from list_actions). It "
                               "changes only what the user sees and how Orcinus shows it, no file. View commands act on the active view; "
                               "in split view, \"pane\" chooses the left or right view first. Returns the state afterwards."),
                false,
                {{QStringLiteral("name"),
                  QJsonObject{{QStringLiteral("type"), QStringLiteral("string")}, {QStringLiteral("description"), QStringLiteral("Name from list_actions")}}},
                 {QStringLiteral("checked"),
                  QJsonObject{{QStringLiteral("type"), QStringLiteral("boolean")},
                              {QStringLiteral("description"),
                               QStringLiteral("For an on/off command: the state wanted; nothing happens if it is already so. Without it "
                                              "the command toggles.")}}},
                 {QStringLiteral("pane"),
                  QJsonObject{{QStringLiteral("type"), QStringLiteral("string")},
                              {QStringLiteral("enum"), QJsonArray{QStringLiteral("left"), QStringLiteral("right")}},
                              {QStringLiteral("description"), QStringLiteral("Split view only: make this view active first")}}}},
                {QStringLiteral("name")},
                {QStringLiteral("name"), QStringLiteral("pane"), QStringLiteral("checked")});
            QJsonObject annotations = trigger.value(QLatin1String("annotations")).toObject();
            annotations.insert(QStringLiteral("idempotentHint"), false);
            trigger.insert(QStringLiteral("annotations"), annotations);
            return trigger;
        }(),
    };
}

QJsonObject describe(const WhaleAiUiAction &action)
{
    // Short: hundreds of them go to the agent.
    QJsonObject result{{QStringLiteral("name"), action.name}, {QStringLiteral("text"), action.text}};
    if (!action.menu.isEmpty()) {
        result.insert(QStringLiteral("menu"), action.menu);
    }
    if (!action.toolTip.isEmpty() && action.toolTip.compare(action.text, Qt::CaseInsensitive) != 0) {
        result.insert(QStringLiteral("tip"), action.toolTip);
    }
    if (action.checkable) {
        result.insert(QStringLiteral("checked"), action.checked);
    }
    if (action.exclusive) {
        result.insert(QStringLiteral("exclusive"), true);
    }
    if (!action.enabled) {
        result.insert(QStringLiteral("enabled"), false);
    }
    return result;
}

QJsonObject toolResult(const QJsonObject &structured, bool error = false)
{
    // Older clients read only the text: the same as JSON.
    return {{QStringLiteral("content"),
             QJsonArray{QJsonObject{{QStringLiteral("type"), QStringLiteral("text")},
                                    {QStringLiteral("text"), QString::fromUtf8(QJsonDocument(structured).toJson(QJsonDocument::Compact))}}}},
            {QStringLiteral("structuredContent"), structured},
            {QStringLiteral("isError"), error}};
}

/** The part of a pending call's key that names the request. */
QString requestKey(const QJsonValue &id)
{
    return id.isString() ? QStringLiteral("s") + id.toString() : QStringLiteral("n") + QString::number(id.toDouble(), 'g', 17);
}

/** A plugin tool (#35, P4) as tools/list shows it. */
QJsonObject pluginToolEntry(const WhaleAiPluginTool &tool)
{
    using Kind = Orcinus::AiToolInfo::Kind;
    const Kind kind = tool.info.kind();
    const QJsonObject properties = tool.info.properties();
    QJsonObject schema{{QStringLiteral("type"), QStringLiteral("object")}, {QStringLiteral("properties"), properties}};
    QStringList order = tool.info.required();
    for (auto it = properties.begin(); it != properties.end(); ++it) {
        if (!order.contains(it.key())) {
            order.append(it.key());
        }
    }
    if (!tool.info.required().isEmpty()) {
        schema.insert(QStringLiteral("required"), QJsonArray::fromStringList(tool.info.required()));
    }
    if (order.size() > 1) {
        schema.insert(WhaleAiMcpServer::propertyOrderKey(), QJsonArray::fromStringList(order));
    }
    QString description = QStringLiteral("From the Orcinus plugin \"%1\". %2").arg(tool.pluginName, tool.info.description());
    if (tool.permission == Orcinus::AiToolInfo::Permission::Ask) {
        description += QStringLiteral(" The user confirms each call in Orcinus; if they decline, do not call it again unless they ask for it.");
    }
    return {{QStringLiteral("name"), tool.name},
            {QStringLiteral("title"), tool.info.title()},
            {QStringLiteral("description"), description},
            {QStringLiteral("inputSchema"), schema},
            {QStringLiteral("annotations"),
             QJsonObject{{QStringLiteral("readOnlyHint"), kind == Kind::Read},
                         {QStringLiteral("destructiveHint"), kind != Kind::Read},
                         {QStringLiteral("idempotentHint"), false},
                         {QStringLiteral("openWorldHint"), kind == Kind::Remote}}}};
}
}

WhaleAiMcpServer::WhaleAiMcpServer(QObject *parent)
    : QObject(parent)
{
}

WhaleAiMcpServer::~WhaleAiMcpServer()
{
    cancelPendingCalls();
    if (m_server) {
        m_server->close();
    }
}

QString WhaleAiMcpServer::propertyOrderKey()
{
    return QStringLiteral("x-orcinus-order");
}

QByteArray WhaleAiMcpServer::serialize(const QJsonObject &message)
{
    QByteArray out;
    writeJson(message, out);
    return out;
}

QStringList WhaleAiMcpServer::unorderedSchemas(const QJsonArray &tools)
{
    QStringList found;
    std::function<void(const QJsonObject &, const QString &)> check = [&](const QJsonObject &schema, const QString &where) {
        const QJsonObject properties = schema.value(QLatin1String("properties")).toObject();
        const QJsonArray required = schema.value(QLatin1String("required")).toArray();
        const QJsonArray order = schema.value(propertyOrderKey()).toArray();
        int optional = 0;
        bool listed = true;
        for (auto it = properties.constBegin(); it != properties.constEnd(); ++it) {
            if (!required.contains(it.key())) {
                ++optional;
            }
            listed = listed && order.contains(it.key());
            const QJsonObject property = it.value().toObject();
            if (property.value(QLatin1String("items")).isObject()) {
                check(property.value(QLatin1String("items")).toObject(), where + QLatin1Char('.') + it.key() + QStringLiteral("[]"));
            } else if (property.contains(QLatin1String("properties"))) {
                check(property, where + QLatin1Char('.') + it.key());
            }
        }
        if (optional >= 2 && !listed) {
            found.append(where);
        }
    };
    for (const QJsonValue &tool : tools) {
        check(tool.toObject().value(QLatin1String("inputSchema")).toObject(), tool.toObject().value(QLatin1String("name")).toString());
    }
    return found;
}

QString WhaleAiMcpServer::name()
{
    return QStringLiteral("orcinus");
}

const QStringList &WhaleAiMcpServer::windowToolNames()
{
    // Each changes only what the user sees or Orcinus' own settings (or reads them), never a file of
    // the user: answered without a click.
    static const QStringList names{QStringLiteral("get_window_state"),
                                   QStringLiteral("list_items"),
                                   QStringLiteral("set_window_state"),
                                   QStringLiteral("set_panel_width"),
                                   QStringLiteral("set_split_ratio"),
                                   QStringLiteral("set_filter"),
                                   QStringLiteral("dismiss_message"),
                                   QStringLiteral("open_in_viewer"),
                                   QStringLiteral("control_viewer"),
                                   // AI9d: Orcinus' own saved settings (an allow-list), applied as the dialog does.
                                   QStringLiteral("list_settings"),
                                   QStringLiteral("set_setting"),
                                   // AI9e4: the user's profiles; applying and saving go into the change log.
                                   QStringLiteral("list_profiles"),
                                   QStringLiteral("apply_profile"),
                                   QStringLiteral("save_profile"),
                                   // CV1: the AI canvas; shows files, never changes them.
                                   QStringLiteral("canvas_show"),
                                   QStringLiteral("canvas_clear"),
                                   QStringLiteral("get_canvas"),
                                   // CV3: writing canvas tools (their own files only, in Orcinus' data folder).
                                   QStringLiteral("tool_guide"),
                                   QStringLiteral("tool_list"),
                                   QStringLiteral("tool_read_file"),
                                   QStringLiteral("tool_write_file"),
                                   QStringLiteral("tool_delete_file"),
                                   QStringLiteral("tool_open"),
                                   QStringLiteral("tool_close"),
                                   QStringLiteral("tool_log"),
                                   QStringLiteral("tool_inspect"),
                                   QStringLiteral("tool_invoke"),
                                   QStringLiteral("tool_screenshot"),
                                   // AI11: the agents of the AI panel, read and proposed.
                                   QStringLiteral("list_agents"),
                                   QStringLiteral("propose_agent"),
                                   // AI12: what there is for a local AI.
                                   QStringLiteral("list_local_models"),
                                   // AI16: Orcinus' memory (notes in its own file; Manual mode asks in the panel).
                                   QStringLiteral("remember"),
                                   QStringLiteral("forget"),
                                   QStringLiteral("list_memories"),
                                   QStringLiteral("search_conversations"),
                                   QStringLiteral("read_conversation"),
                                   // The title the conversation is listed by (not one the user gave).
                                   QStringLiteral("set_conversation_title")};
    return names;
}

QList<WhaleAiWindowTool> WhaleAiMcpServer::windowTools() const
{
    QList<WhaleAiWindowTool> result;
    for (const WhaleAiWindowTool &tool : m_viewActions.windowTools) {
        if (windowToolNames().contains(tool.name) && tool.call) {
            result.append(tool);
        }
    }
    return result;
}

QString WhaleAiMcpServer::ownTool(const WhaleAcpToolCall &toolCall)
{
    auto known = [](const QString &tool) {
        return toolNames().contains(tool) || windowToolNames().contains(tool) || isPluginToolName(tool) ? tool : QString();
    };
    // Claude Agent: the MCP server and the tool in its own _meta.
    const QJsonObject claude = toolCall.meta.value(QLatin1String("claudeCode")).toObject();
    if (claude.value(QLatin1String("mcpServer")).toObject().value(QLatin1String("name")).toString() == name()) {
        const QString prefix = QStringLiteral("mcp__%1__").arg(name());
        const QString tool = claude.value(QLatin1String("toolName")).toString();
        return tool.startsWith(prefix) ? known(tool.mid(prefix.size())) : QString();
    }
    // Codex: server and tool in rawInput.
    const QJsonObject input = toolCall.rawInput.toObject();
    if (input.value(QLatin1String("server")).toString() == name() && input.contains(QLatin1String("tool"))) {
        return known(input.value(QLatin1String("tool")).toString());
    }
    // OpenCode: only the title; so only exactly that, and nothing that names files.
    const QString prefix = name() + QLatin1Char('_');
    if (toolCall.title.startsWith(prefix) && (toolCall.kind.isEmpty() || toolCall.kind == QLatin1String("other")) && toolCall.locations.isEmpty()) {
        return known(toolCall.title.mid(prefix.size()));
    }
    return QString();
}

QString WhaleAiMcpServer::relay()
{
    const QString local = QCoreApplication::applicationDirPath() + QStringLiteral("/orcinus-mcp");
    if (QFileInfo(local).isExecutable()) {
        return local;
    }
    const QString installed = QStringLiteral(WHALE_MCP_INSTALLED);
    if (QFileInfo(installed).isExecutable()) {
        return installed;
    }
    return QString();
}

bool WhaleAiMcpServer::listen()
{
    const QString base = baseFolder();
    if (!QDir().mkpath(base)) {
        m_error = i18nc("@info %1 is a folder", "Cannot create %1.", base);
        return false;
    }
    QFile::setPermissions(base, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
    removeLeftovers(base);

    // Made with 0700.
    m_dir = std::make_unique<QTemporaryDir>(base + QStringLiteral("/c-XXXXXX"));
    if (!m_dir->isValid()) {
        m_error = m_dir->errorString();
        m_dir.reset();
        return false;
    }
    m_server = new QLocalServer(this);
    m_server->setSocketOptions(QLocalServer::UserAccessOption);
    if (!m_server->listen(m_dir->filePath(QStringLiteral("mcp")))) {
        m_error = m_server->errorString();
        delete m_server;
        m_server = nullptr;
        m_dir.reset();
        return false;
    }
    connect(m_server, &QLocalServer::newConnection, this, &WhaleAiMcpServer::newConnection);

    QByteArray random(24, Qt::Uninitialized);
    QRandomGenerator::system()->fillRange(reinterpret_cast<quint32 *>(random.data()), random.size() / sizeof(quint32));
    m_token = QString::fromLatin1(random.toHex());
    return true;
}

QString WhaleAiMcpServer::errorString() const
{
    return m_error;
}

QString WhaleAiMcpServer::socketPath() const
{
    return m_server ? m_server->fullServerName() : QString();
}

QString WhaleAiMcpServer::token() const
{
    return m_token;
}

WhaleAcpMcpServer WhaleAiMcpServer::mcpServer(const QString &program) const
{
    WhaleAcpMcpServer server;
    server.name = name();
    server.command = program;
    server.arguments = {QStringLiteral("--socket"), socketPath(), QStringLiteral("--token"), m_token};
    return server;
}

void WhaleAiMcpServer::setContextProvider(const std::function<WhaleAiContext()> &provider)
{
    m_contextProvider = provider;
}

void WhaleAiMcpServer::setViewActions(const WhaleAiViewActions &actions)
{
    m_viewActions = actions;
}

void WhaleAiMcpServer::newConnection()
{
    while (QLocalSocket *socket = m_server->nextPendingConnection()) {
        socket->setParent(this);
        m_authorized.insert(socket, false);
        connect(socket, &QLocalSocket::readyRead, this, [this, socket] {
            readConnection(socket);
        });
        connect(socket, &QLocalSocket::disconnected, this, [this, socket] {
            m_authorized.remove(socket);
            // The agent is gone: its calls need no answer.
            const QString prefix = QString::number(quintptr(socket), 16) + QLatin1Char(':');
            const QStringList keys = m_pending.keys();
            for (const QString &key : keys) {
                if (key.startsWith(prefix)) {
                    cancelCall(key);
                }
            }
            socket->deleteLater();
        });
    }
}

void WhaleAiMcpServer::readConnection(QLocalSocket *socket)
{
    while (socket->canReadLine()) {
        const QByteArray line = socket->readLine(MaxLine + 1).trimmed();
        if (!m_authorized.value(socket)) {
            if (m_token.isEmpty() || line != m_token.toLatin1()) {
                qCWarning(WhaleAiDebug) << "MCP connection with a wrong token closed";
                m_authorized.remove(socket);
                socket->abort();
                socket->deleteLater();
                return;
            }
            m_authorized.insert(socket, true);
            continue;
        }
        if (line.isEmpty()) {
            continue;
        }
        QJsonParseError parseError;
        const QJsonDocument document = QJsonDocument::fromJson(line, &parseError);
        QJsonObject answer;
        if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
            answer = errorResponse(QJsonValue::Null, -32700, QStringLiteral("Parse error"));
        } else {
            m_connectionKey = QString::number(quintptr(socket), 16);
            QPointer<QLocalSocket> guard(socket);
            answer = handle(document.object(), [guard](const QJsonObject &response) {
                if (guard && guard->state() == QLocalSocket::ConnectedState) {
                    guard->write(serialize(response) + '\n');
                }
            });
            m_connectionKey.clear();
        }
        if (!answer.isEmpty()) {
            socket->write(serialize(answer) + '\n');
        }
    }
    if (socket->bytesAvailable() > MaxLine) {
        qCWarning(WhaleAiDebug) << "MCP connection closed: message too long";
        socket->abort();
    }
}

QJsonObject WhaleAiMcpServer::handle(const QJsonObject &message, const std::function<void(const QJsonObject &response)> &later)
{
    const QString method = message.value(QLatin1String("method")).toString();
    const bool isRequest = message.contains(QLatin1String("id"));
    const QJsonValue id = message.value(QLatin1String("id"));
    if (method.isEmpty()) {
        // A response: we send no requests.
        return isRequest && !message.contains(QLatin1String("result")) && !message.contains(QLatin1String("error"))
            ? errorResponse(id, -32600, QStringLiteral("Invalid request"))
            : QJsonObject();
    }
    const QJsonObject params = message.value(QLatin1String("params")).toObject();
    if (!isRequest) {
        // A plugin tool's call the agent gave up; notifications/initialized: nothing to do.
        if (method == QLatin1String("notifications/cancelled")) {
            cancelCall(m_connectionKey + QLatin1Char(':') + requestKey(params.value(QLatin1String("requestId"))));
        }
        return QJsonObject();
    }
    if (method == QLatin1String("initialize")) {
        const QString asked = params.value(QLatin1String("protocolVersion")).toString();
        return response(
            id,
            {{QStringLiteral("protocolVersion"), protocolVersions().contains(asked) ? asked : protocolVersions().constFirst()},
             {QStringLiteral("capabilities"), QJsonObject{{QStringLiteral("tools"), QJsonObject{{QStringLiteral("listChanged"), true}}}}},
             {QStringLiteral("serverInfo"),
              QJsonObject{{QStringLiteral("name"), QStringLiteral("orcinus")}, {QStringLiteral("version"), QCoreApplication::applicationVersion()}}},
             {QStringLiteral("instructions"),
              QStringLiteral("Tools of the Orcinus file manager the user is chatting with you from. They show where the user is, and change how Orcinus shows "
                             "it. They never change the user's files, so they are allowed in every mode, also in a plan or read-only mode; "
                             "only set_setting and save_profile (Orcinus' own saved settings and profiles) and writing, opening or using "
                             "canvas tools (tool_write_file, tool_delete_file, tool_open, tool_invoke) are refused in a read-only mode. "
                             "Show your work (images, sounds, file lists, texts) on the AI canvas with canvas_show; to build a tool the user "
                             "keeps, read tool_guide first. list_agents shows the AI agents set up in Orcinus; propose_agent suggests a new one, "
                             "which the user adds themselves; list_local_models shows local inference servers and their models. Operate Orcinus only through "
                             "these tools, never through D-Bus or input "
                             "automation.")}});
    }
    if (method == QLatin1String("ping")) {
        return response(id, QJsonObject());
    }
    if (method == QLatin1String("tools/list")) {
        QJsonArray all = tools();
        for (const WhaleAiWindowTool &windowTool : windowTools()) {
            all.append(tool(windowTool.name,
                            windowTool.title,
                            windowTool.description,
                            windowTool.readOnly,
                            windowTool.properties,
                            windowTool.required,
                            windowTool.propertyOrder));
        }
        const QList<WhaleAiPluginTool> fromPlugins = pluginTools();
        for (const WhaleAiPluginTool &pluginTool : fromPlugins) {
            all.append(pluginToolEntry(pluginTool));
        }
        return response(id, {{QStringLiteral("tools"), all}});
    }
    if (method == QLatin1String("tools/call")) {
        const QString name = params.value(QLatin1String("name")).toString();
        if (isPluginToolName(name)) {
            const QList<WhaleAiPluginTool> plugins = pluginTools();
            const auto it = std::find_if(plugins.cbegin(), plugins.cend(), [&name](const WhaleAiPluginTool &tool) {
                return tool.name == name;
            });
            if (it == plugins.cend()) {
                return errorResponse(id, -32602, QStringLiteral("Unknown tool: %1").arg(name));
            }
            if (!later) {
                Q_EMIT toolCalled(name, true);
                return response(id, toolResult(toolError(QStringLiteral("This tool cannot be called here.")), true));
            }
            callPluginTool(*it, id, params.value(QLatin1String("arguments")).toObject(), later);
            return QJsonObject();
        }
        bool known = false;
        const QJsonObject result = callTool(name, params.value(QLatin1String("arguments")).toObject(), &known);
        if (!known) {
            return errorResponse(id, -32602, QStringLiteral("Unknown tool: %1").arg(name));
        }
        Q_EMIT toolCalled(name, result.value(QLatin1String("isError")).toBool());
        return response(id, result);
    }
    return errorResponse(id, -32601, QStringLiteral("Method not found: %1").arg(method));
}

QList<WhaleAiPluginTool> WhaleAiMcpServer::pluginTools() const
{
    if (!m_viewActions.pluginTools) {
        return {};
    }
    QList<WhaleAiPluginTool> tools = m_viewActions.pluginTools();
    tools.removeIf([](const WhaleAiPluginTool &tool) {
        return tool.permission == Orcinus::AiToolInfo::Permission::Denied || !isPluginToolName(tool.name);
    });
    return tools;
}

bool WhaleAiMcpServer::isPluginToolName(const QString &name)
{
    // Orcinus' own tools never have "__"; MCP allows 64 characters, of which Claude's prefix
    // "mcp__orcinus__" takes 14.
    static const QRegularExpression pattern(QStringLiteral("^[a-z0-9][a-z0-9_]*__[a-z0-9][a-z0-9_]*$"));
    return name.size() <= 50 && pattern.match(name).hasMatch();
}

QString WhaleAiMcpServer::checkArguments(const Orcinus::AiToolInfo &info, const QJsonObject &arguments)
{
    const QJsonObject properties = info.properties();
    const QStringList required = info.required();
    for (const QString &name : required) {
        if (!arguments.contains(name) || arguments.value(name).isNull()) {
            return QStringLiteral("\"%1\" is required.").arg(name);
        }
    }
    for (auto it = arguments.begin(); it != arguments.end(); ++it) {
        if (!properties.contains(it.key())) {
            return QStringLiteral("There is no argument \"%1\".").arg(it.key());
        }
        const QString type = properties.value(it.key()).toObject().value(QLatin1String("type")).toString();
        const QJsonValue value = it.value();
        bool right = true;
        if (type == QLatin1String("string")) {
            right = value.isString();
        } else if (type == QLatin1String("number")) {
            right = value.isDouble();
        } else if (type == QLatin1String("integer")) {
            right = value.isDouble() && value.toDouble() == std::floor(value.toDouble());
        } else if (type == QLatin1String("boolean")) {
            right = value.isBool();
        } else if (type == QLatin1String("array")) {
            right = value.isArray();
        } else if (type == QLatin1String("object")) {
            right = value.isObject();
        }
        if (!right) {
            return QStringLiteral("\"%1\" must be of the type %2.").arg(it.key(), type);
        }
    }
    return QString();
}

void WhaleAiMcpServer::callPluginTool(const WhaleAiPluginTool &tool,
                                      const QJsonValue &id,
                                      const QJsonObject &arguments,
                                      const std::function<void(const QJsonObject &response)> &later)
{
    auto refuse = [this, &tool, &id, &later](const QString &message) {
        Q_EMIT toolCalled(tool.name, true);
        later(response(id, toolResult(toolError(message), true)));
    };
    const QString problem = checkArguments(tool.info, arguments);
    if (!problem.isEmpty()) {
        refuse(problem);
        return;
    }
    const bool ask = tool.permission == Orcinus::AiToolInfo::Permission::Ask;
    if (ask && !m_viewActions.confirm) {
        refuse(QStringLiteral("This tool needs the user's confirmation, which is not possible now."));
        return;
    }
    const QString key = m_connectionKey + QLatin1Char(':') + requestKey(id) + QLatin1Char(':') + QString::number(++m_callSerial);
    PendingCall pending;
    pending.answer = later;
    pending.id = id;
    pending.requestKey = m_connectionKey + QLatin1Char(':') + requestKey(id);

    QPointer<WhaleAiMcpServer> guard(this);
    auto run = [guard, key, tool, arguments] {
        if (!guard || !guard->m_pending.contains(key)) {
            return;
        }
        auto *call = new Orcinus::AiToolCall(tool.info.id(), arguments, guard);
        guard->m_pending[key].call = call;
        connect(call, &Orcinus::AiToolCall::done, guard, [guard, key, tool, call](const QJsonObject &result, bool error, const QString &notice) {
            call->deleteLater();
            const PendingCall done = guard->m_pending.take(key);
            Q_EMIT guard->toolCalled(tool.name, error);
            Q_EMIT guard->pluginToolUsed(tool.pluginName, tool.info.title(), error, notice);
            if (done.answer) {
                done.answer(response(done.id, toolResult(result, error)));
            }
        });
        if (!tool.start || !tool.start(call)) {
            call->fail(QStringLiteral("The plugin is not available any more."));
        }
    };
    if (!ask) {
        m_pending.insert(key, pending);
        run();
        return;
    }
    pending.waiting = std::make_shared<bool>(true);
    const std::shared_ptr<bool> waiting = pending.waiting;
    m_pending.insert(key, pending);
    std::function<void()> withdraw = m_viewActions.confirm(tool, arguments, [guard, key, waiting, run, name = tool.name](bool allowed) {
        if (!guard || !*waiting || !guard->m_pending.contains(key)) {
            return;
        }
        *waiting = false;
        if (allowed) {
            run();
            return;
        }
        const PendingCall declined = guard->m_pending.take(key);
        Q_EMIT guard->toolCalled(name, true);
        declined.answer(
            response(declined.id,
                     toolResult(toolError(QStringLiteral("The user declined this call. Do not call it again unless the user asks for it.")), true)));
    });
    // Answered at once, or still waiting.
    if (*waiting && m_pending.contains(key)) {
        m_pending[key].withdraw = withdraw;
    }
}

void WhaleAiMcpServer::cancelCall(const QString &key)
{
    // By request (notifications/cancelled) or exactly.
    const QStringList keys = m_pending.keys();
    for (const QString &candidate : keys) {
        if (candidate != key && m_pending.value(candidate).requestKey != key) {
            continue;
        }
        const PendingCall pending = m_pending.take(candidate);
        if (pending.waiting && *pending.waiting) {
            *pending.waiting = false;
            if (pending.withdraw) {
                pending.withdraw();
            }
        }
        if (pending.call) {
            pending.call->disconnect(this);
            pending.call->cancel();
            pending.call->deleteLater();
        }
    }
}

void WhaleAiMcpServer::cancelPendingCalls()
{
    const QStringList keys = m_pending.keys();
    for (const QString &key : keys) {
        cancelCall(key);
    }
}

int WhaleAiMcpServer::pendingCalls() const
{
    return m_pending.size();
}

void WhaleAiMcpServer::notifyToolsChanged()
{
    const QByteArray line =
        serialize({{QStringLiteral("jsonrpc"), QStringLiteral("2.0")}, {QStringLiteral("method"), QStringLiteral("notifications/tools/list_changed")}}) + '\n';
    for (auto it = m_authorized.cbegin(); it != m_authorized.cend(); ++it) {
        if (it.value() && it.key()->state() == QLocalSocket::ConnectedState) {
            it.key()->write(line);
        }
    }
}

QJsonObject WhaleAiMcpServer::callTool(const QString &name, const QJsonObject &arguments, bool *known)
{
    *known = true;
    bool error = false;
    if (name == QLatin1String("get_location")) {
        return toolResult(location());
    }
    if (name == QLatin1String("get_selection")) {
        return toolResult(selection());
    }
    if (name == QLatin1String("set_location")) {
        const QJsonObject result = setLocation(arguments, &error);
        return toolResult(result, error);
    }
    if (name == QLatin1String("select_items")) {
        const QJsonObject result = selectItems(arguments, &error);
        return toolResult(result, error);
    }
    if (name == QLatin1String("list_actions")) {
        const QJsonObject result = listActions(arguments, &error);
        return toolResult(result, error);
    }
    if (name == QLatin1String("trigger_action")) {
        const QJsonObject result = triggerAction(arguments, &error);
        return toolResult(result, error);
    }
    for (const WhaleAiWindowTool &windowTool : windowTools()) {
        if (windowTool.name == name) {
            QString notice;
            QJsonObject result = windowTool.call(arguments, &error, &notice);
            if (!error && !notice.isEmpty()) {
                Q_EMIT windowToolUsed(notice);
            }
            // An image (CV3, tool_screenshot) goes as an image content block, not as text.
            const QJsonObject image = result.take(QLatin1String("_mcpImage")).toObject();
            QJsonObject wrapped = toolResult(error && !result.contains(QLatin1String("error")) ? toolError(QStringLiteral("It did not work.")) : result, error);
            if (!image.isEmpty()) {
                QJsonArray content = wrapped.value(QLatin1String("content")).toArray();
                content.prepend(QJsonObject{{QStringLiteral("type"), QStringLiteral("image")},
                                            {QStringLiteral("data"), image.value(QLatin1String("data"))},
                                            {QStringLiteral("mimeType"), image.value(QLatin1String("mimeType"))}});
                wrapped.insert(QStringLiteral("content"), content);
            }
            return wrapped;
        }
    }
    *known = false;
    return QJsonObject();
}

QJsonObject WhaleAiMcpServer::setLocation(const QJsonObject &arguments, bool *error)
{
    *error = true;
    const QString path = arguments.value(QLatin1String("path")).toString();
    if (path.isEmpty() || !QDir::isAbsolutePath(path)) {
        return toolError(QStringLiteral("\"path\" must be an absolute path."));
    }
    const QString clean = QDir::cleanPath(path);
    if (!QFileInfo(clean).isDir()) {
        return toolError(QStringLiteral("Not an existing folder: %1").arg(clean));
    }
    if (!m_viewActions.openFolder) {
        return toolError(QStringLiteral("Orcinus cannot change its view here."));
    }
    m_viewActions.openFolder(clean);
    *error = false;
    Q_EMIT locationSet(clean);
    return {{QStringLiteral("folder"), clean}};
}

QJsonObject WhaleAiMcpServer::selectItems(const QJsonObject &arguments, bool *error)
{
    *error = true;
    const QJsonValue value = arguments.value(QLatin1String("items"));
    if (!value.isArray()) {
        return toolError(QStringLiteral("\"items\" must be a list of names or paths."));
    }
    const QJsonArray items = value.toArray();
    if (items.size() > MaxSelection) {
        return toolError(QStringLiteral("At most %1 items.").arg(MaxSelection));
    }
    const WhaleAiContext context = m_contextProvider ? m_contextProvider() : WhaleAiContext();
    if (context.folder.isEmpty()) {
        return toolError(QStringLiteral("The active view does not show a local folder."));
    }
    const QString folder = QDir::cleanPath(context.folder);
    if (!m_viewActions.select) {
        return toolError(QStringLiteral("Orcinus cannot change its view here."));
    }
    QStringList found;
    QJsonArray notFound;
    for (const QJsonValue &item : items) {
        const QString text = item.toString();
        QString path;
        if (QDir::isAbsolutePath(text)) {
            path = QDir::cleanPath(text);
        } else if (!text.isEmpty() && !text.contains(QLatin1Char('/')) && text != QLatin1String(".") && text != QLatin1String("..")) {
            path = QDir::cleanPath(QDir(folder).filePath(text));
        }
        const QFileInfo info(path);
        // Directly in the folder: what the view lists.
        if (path.isEmpty() || info.absolutePath() != folder || !(info.exists() || info.isSymLink())) {
            notFound.append(text);
        } else if (!found.contains(path)) {
            found.append(path);
        }
    }
    *error = false;
    if (!found.isEmpty()) {
        m_viewActions.select(found);
        Q_EMIT itemsSelected(found.size());
    }
    return {{QStringLiteral("folder"), folder}, {QStringLiteral("selected"), int(found.size())}, {QStringLiteral("notFound"), notFound}};
}

QList<WhaleAiUiAction> WhaleAiMcpServer::allowedActions() const
{
    QList<WhaleAiUiAction> result;
    if (!m_viewActions.actions) {
        return result;
    }
    const QList<WhaleAiUiAction> all = m_viewActions.actions();
    for (const WhaleAiUiAction &action : all) {
        if (WhaleAiUiActions::access(action.name) == WhaleAiUiActions::Access::Allowed && !action.text.isEmpty()) {
            result.append(action);
        }
    }
    return result;
}

QJsonObject WhaleAiMcpServer::listActions(const QJsonObject &arguments, bool *error)
{
    *error = true;
    const QJsonValue filterValue = arguments.value(QLatin1String("filter"));
    if (!filterValue.isUndefined() && !filterValue.isNull() && !filterValue.isString()) {
        return toolError(QStringLiteral("\"filter\" must be a string."));
    }
    if (!m_viewActions.actions) {
        return toolError(QStringLiteral("Orcinus cannot list its commands here."));
    }
    const QStringList words = filterValue.toString().split(QLatin1Char(' '), Qt::SkipEmptyParts);
    QJsonArray actions;
    for (const WhaleAiUiAction &action : allowedActions()) {
        const QString haystack = action.name + QLatin1Char(' ') + action.text + QLatin1Char(' ') + action.menu + QLatin1Char(' ') + action.toolTip;
        const bool matches = std::all_of(words.cbegin(), words.cend(), [&haystack](const QString &word) {
            return haystack.contains(word, Qt::CaseInsensitive);
        });
        if (matches) {
            actions.append(describe(action));
        }
    }
    *error = false;
    return {{QStringLiteral("count"), int(actions.size())}, {QStringLiteral("actions"), actions}};
}

QJsonObject WhaleAiMcpServer::triggerAction(const QJsonObject &arguments, bool *error)
{
    *error = true;
    const QString name = arguments.value(QLatin1String("name")).toString();
    if (name.isEmpty()) {
        return toolError(QStringLiteral("\"name\" must be the name of a command (see list_actions)."));
    }
    const WhaleAiUiActions::Access access = WhaleAiUiActions::access(name);
    if (access != WhaleAiUiActions::Access::Allowed) {
        return toolError(QStringLiteral("\"%1\" is not available: %2").arg(name, WhaleAiUiActions::reason(access)));
    }
    const QJsonValue checkedValue = arguments.value(QLatin1String("checked"));
    if (!checkedValue.isUndefined() && !checkedValue.isNull() && !checkedValue.isBool()) {
        return toolError(QStringLiteral("\"checked\" must be true or false."));
    }
    const QJsonValue paneValue = arguments.value(QLatin1String("pane"));
    int pane = -1;
    if (!paneValue.isUndefined() && !paneValue.isNull()) {
        if (paneValue.toString() == QLatin1String("left")) {
            pane = 0;
        } else if (paneValue.toString() == QLatin1String("right")) {
            pane = 1;
        } else {
            return toolError(QStringLiteral("\"pane\" must be \"left\" or \"right\"."));
        }
    }
    if (!m_viewActions.actions || !m_viewActions.trigger) {
        return toolError(QStringLiteral("Orcinus cannot run its commands here."));
    }
    auto find = [this, &name]() -> std::optional<WhaleAiUiAction> {
        const QList<WhaleAiUiAction> actions = allowedActions();
        for (const WhaleAiUiAction &action : actions) {
            if (action.name == name) {
                return action;
            }
        }
        return std::nullopt;
    };
    if (pane >= 0 && !(m_viewActions.activatePane && m_viewActions.activatePane(pane))) {
        return toolError(QStringLiteral("There is no split view; leave out \"pane\"."));
    }
    // After choosing the view: whether a command is enabled can depend on it.
    const std::optional<WhaleAiUiAction> before = find();
    if (!before) {
        return toolError(QStringLiteral("Unknown command \"%1\" (see list_actions).").arg(name));
    }
    if (!before->enabled) {
        return toolError(QStringLiteral("\"%1\" is disabled at the moment.").arg(name));
    }
    if (checkedValue.isBool()) {
        if (!before->checkable) {
            return toolError(QStringLiteral("\"%1\" is not an on/off command; leave out \"checked\".").arg(name));
        }
        if (before->checked == checkedValue.toBool()) {
            *error = false;
            QJsonObject result = describe(*before);
            result.insert(QStringLiteral("unchanged"), true);
            return result;
        }
        if (before->exclusive && !checkedValue.toBool()) {
            return toolError(QStringLiteral("\"%1\" is one of a group; turn on another one instead.").arg(name));
        }
    }
    m_viewActions.trigger(name);
    const WhaleAiUiAction after = find().value_or(*before);
    *error = false;
    Q_EMIT actionTriggered(after);
    QJsonObject result = describe(after);
    // What the view is like now: a command can change more than it says (Sort By ▸ Size also
    // sorts descending), and the agent should report what the user sees.
    if (m_viewActions.viewState) {
        const QJsonObject view = m_viewActions.viewState();
        if (!view.isEmpty()) {
            result.insert(QStringLiteral("view"), view);
        }
    }
    return result;
}

QJsonObject WhaleAiMcpServer::location()
{
    const WhaleAiContext context = m_contextProvider ? m_contextProvider() : WhaleAiContext();
    QJsonObject result;
    if (context.folder.isEmpty()) {
        result.insert(QStringLiteral("folder"), QJsonValue::Null);
        result.insert(QStringLiteral("note"), QStringLiteral("The active view does not show a local folder."));
    } else {
        result.insert(QStringLiteral("folder"), context.folder);
    }
    if (!context.otherFolder.isEmpty()) {
        result.insert(QStringLiteral("otherFolder"), context.otherFolder);
    }
    const int pane = m_viewActions.activePane ? m_viewActions.activePane() : -1;
    if (pane >= 0) {
        result.insert(QStringLiteral("activeView"), pane == 0 ? QStringLiteral("left") : QStringLiteral("right"));
    }
    return result;
}

QJsonObject WhaleAiMcpServer::selection()
{
    const WhaleAiContext context = m_contextProvider ? m_contextProvider() : WhaleAiContext();
    QJsonArray items;
    for (const QString &path : context.selection) {
        if (items.size() == MaxSelection) {
            break;
        }
        items.append(path);
    }
    QJsonObject result{{QStringLiteral("count"), int(context.selection.size())},
                       {QStringLiteral("items"), items},
                       {QStringLiteral("truncated"), context.selection.size() > MaxSelection}};
    result.insert(QStringLiteral("folder"), context.folder.isEmpty() ? QJsonValue(QJsonValue::Null) : QJsonValue(context.folder));
    return result;
}
