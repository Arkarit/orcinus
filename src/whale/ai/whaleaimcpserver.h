/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef WHALEAIMCPSERVER_H
#define WHALEAIMCPSERVER_H

#include "whaleacptypes.h"
#include "whaleaicontext.h"
#include "whaleaiuiactions.h"

#include "orcinus/aitool.h"
#include <QHash>

#include <QHash>
#include <QJsonObject>
#include <QObject>
#include <QPointer>

#include <functional>
#include <memory>

/**
 * A tool of the back channel that the window implements (AI9: window, panels, messages, viewer).
 * Only the names in WhaleAiMcpServer::windowToolNames() are offered; texts for the agent are English.
 */
struct WhaleAiWindowTool {
    QString name;
    QString title;
    QString description;
    bool readOnly = false;
    /** The JSON schema properties of the arguments, and which are required. */
    QJsonObject properties;
    QStringList required;
    /**
     * Runs the tool. Sets @p error on wrong arguments or when it cannot be done, and @p notice to
     * a line for the transcript (translated) when it changed what the user sees.
     */
    std::function<QJsonObject(const QJsonObject &arguments, bool *error, QString *notice)> call;
    /** The order of the properties in the schema, see WhaleAiMcpServer::propertyOrderKey(). */
    QStringList propertyOrder = {};
};

/**
 * A tool of a window plugin (#35, P4), see Orcinus::AiToolInfo. The window collects them from its
 * plugins' extensions; the server offers those the user allows.
 */
struct WhaleAiPluginTool {
    /** The name for the agent: "<pluginId>__<id>". */
    QString name;
    /** The plugin's ID, under which the user's permission is stored. */
    QString pluginId;
    /** The plugin's name, for the agent and the user. */
    QString pluginName;
    Orcinus::AiToolInfo info{QString(), QString(), QString(), Orcinus::AiToolInfo::Kind::Read};
    /** The user's choice for this tool; Denied ones are not offered. */
    Orcinus::AiToolInfo::Permission permission = Orcinus::AiToolInfo::Permission::Ask;
    /**
     * Hands a call to the extension, which answers it (see Orcinus::AiToolCall); the server owns
     * the call. False if the extension is gone; then the call is not answered.
     */
    std::function<bool(Orcinus::AiToolCall *call)> start;
};

/** What the back channel may do in the window (AI6c); set by the window, like the context. */
struct WhaleAiViewActions {
    /** Opens @p folder (absolute, an existing local folder) in the active view. */
    std::function<void(const QString &folder)> openFolder;
    /** Selects @p paths (in the folder of the active view) there, instead of what was selected. */
    std::function<void(const QStringList &paths)> select;
    /** The actions of the window (AI9b), visible ones only, without pure submenus. */
    std::function<QList<WhaleAiUiAction>()> actions;
    /** Triggers the action @p name of the window. */
    std::function<void(const QString &name)> trigger;
    /** Makes the left (0) or right (1) view of the split view active; false without split view. */
    std::function<bool(int pane)> activatePane;
    /** The active view: left (0) or right (1) in split view, -1 without split view. */
    std::function<int()> activePane;
    /** Tools of the window (AI9); see WhaleAiWindowTool. */
    QList<WhaleAiWindowTool> windowTools;
    /** The active view after a command: folder, mode, sorting (optional). */
    std::function<QJsonObject()> viewState;
    /** The tools of window plugins (#35, P4), asked for each tools/list and tools/call. */
    std::function<QList<WhaleAiPluginTool>()> pluginTools;
    /**
     * Asks the user whether @p tool may run with @p arguments (permission Ask) and calls
     * @p answer with the decision, now or later. Without it, such tools are refused.
     * @return What takes the question back when the call is cancelled before the answer (may be empty).
     */
    std::function<std::function<void()>(const WhaleAiPluginTool &tool, const QJsonObject &arguments, const std::function<void(bool allowed)> &answer)> confirm;
};

class QLocalServer;
class QLocalSocket;
class QTemporaryDir;

/**
 * @brief The back channel of an AI agent (AI6): the MCP server of one conversation.
 *
 * Listens on a private Unix socket ($XDG_RUNTIME_DIR/orcinus-ai/<random>/mcp). The agent starts
 * orcinus-mcp (mcpServer()), which relays its stdio here after the token. Nothing that arrives
 * is trusted: the agent's own commands can open the socket too, so every check is here. See
 * .privatedoc/ai-support-plan.md (AI6).
 */
class WhaleAiMcpServer : public QObject
{
    Q_OBJECT

public:
    /** At most this many items in get_selection and select_items. */
    static constexpr int MaxSelection = 500;
    /** The name of the server in session/new. */
    static QString name();
    /** The window tools that may be offered (AI9); others in WhaleAiViewActions are ignored. */
    static const QStringList &windowToolNames();

    explicit WhaleAiMcpServer(QObject *parent = nullptr);
    ~WhaleAiMcpServer() override;

    /** @return The relay: next to the program (build tree), else the installed one; empty if none. */
    static QString relay();

    /** Starts listening; removes the folders of conversations whose socket is gone. */
    bool listen();
    QString errorString() const;
    /** The socket; empty before listen(). */
    QString socketPath() const;
    QString token() const;

    /** For session/new: @p program (relay()) with the socket and the token. */
    WhaleAcpMcpServer mcpServer(const QString &program) const;

    /** Where the user is, as the panel sends it (folder, selection, other split view). */
    void setContextProvider(const std::function<WhaleAiContext()> &provider);
    /** What set_location and select_items do; without them they answer with an error. */
    void setViewActions(const WhaleAiViewActions &actions);

    /**
     * @return The name of our tool @p toolCall calls, as the agents checked in AI6b say it, or an
     *         empty string if it is not one of ours (then the user answers the request).
     */
    static QString ownTool(const WhaleAcpToolCall &toolCall);

    /**
     * Answers one JSON-RPC message; for the tests. @return The response, empty for a notification
     * and for a call that answers later: that answer goes to @p later (a call without @p later
     * is refused if it cannot answer at once).
     */
    QJsonObject handle(const QJsonObject &message, const std::function<void(const QJsonObject &response)> &later = {});

    /** Tells the connected agents that the tool list changed (notifications/tools/list_changed). */
    void notifyToolsChanged();

    /** Gives up all calls that wait for a plugin or for the user. */
    void cancelPendingCalls();

    /** @return The number of calls that wait for a plugin or for the user; for the tests. */
    int pendingCalls() const;

    /**
     * Checks @p arguments against the schema of @p info: required ones there, known types right.
     * @return An error message for the agent, or an empty string.
     */
    static QString checkArguments(const Orcinus::AiToolInfo &info, const QJsonObject &arguments);

    /** @return Whether @p name has the form of a plugin tool ("<plugin>__<tool>"). */
    static bool isPluginToolName(const QString &name);

    /**
     * The key of a schema object that lists the order of its "properties". QJsonObject sorts keys,
     * but local models (llama.cpp grammars in LM Studio) only accept properties in the order the
     * schema lists them: with a sorted block schema, "title" left only "url" to follow (agent
     * tests, 2026-11-17). serialize() writes the properties in this order and drops the key.
     */
    static QString propertyOrderKey();

    /** @return @p message as one compact line of JSON, schema properties in their given order. */
    static QByteArray serialize(const QJsonObject &message);

    /**
     * For the tests: the schemas in @p tools (a tools/list result) with two or more optional
     * properties but no order listing all of them, as "tool" or "tool.property[]".
     */
    static QStringList unorderedSchemas(const QJsonArray &tools);

Q_SIGNALS:
    /** A tool was called (the result is already sent). */
    void toolCalled(const QString &name, bool error);
    /** set_location opened @p folder. */
    void locationSet(const QString &folder);
    /** select_items selected @p count items. */
    void itemsSelected(int count);
    /** trigger_action triggered @p action; its state is the one afterwards. */
    void actionTriggered(const WhaleAiUiAction &action);
    /** A window tool changed what the user sees; @p notice says what, for the transcript. */
    void windowToolUsed(const QString &notice);
    /** A plugin tool (#35, P4) answered; @p notice is the plugin's line for the transcript, if any. */
    void pluginToolUsed(const QString &pluginName, const QString &title, bool error, const QString &notice);

private:
    void newConnection();
    void readConnection(QLocalSocket *socket);
    QJsonObject callTool(const QString &name, const QJsonObject &arguments, bool *known);
    QJsonObject location();
    QJsonObject selection();
    QJsonObject setLocation(const QJsonObject &arguments, bool *error);
    QJsonObject selectItems(const QJsonObject &arguments, bool *error);
    QJsonObject listActions(const QJsonObject &arguments, bool *error);
    QJsonObject triggerAction(const QJsonObject &arguments, bool *error);
    /** The actions the agent may use. */
    QList<WhaleAiUiAction> allowedActions() const;
    /** The window tools set and allowed. */
    QList<WhaleAiWindowTool> windowTools() const;
    /** The plugin tools the user allows or wants to be asked about. */
    QList<WhaleAiPluginTool> pluginTools() const;
    /** Calls a plugin tool; the answer goes to @p later. */
    void callPluginTool(const WhaleAiPluginTool &tool,
                        const QJsonValue &id,
                        const QJsonObject &arguments,
                        const std::function<void(const QJsonObject &response)> &later);
    void cancelCall(const QString &key);

    struct PendingCall {
        QPointer<Orcinus::AiToolCall> call;
        /** Gives up the wait for the user's answer. */
        std::shared_ptr<bool> waiting;
        /** Takes the question to the user back. */
        std::function<void()> withdraw;
        std::function<void(const QJsonObject &response)> answer;
        QJsonValue id;
        /** "<socket>:<request>", for notifications/cancelled. */
        QString requestKey;
    };
    /** By "<socket>:<id>"; the socket part is empty for calls from the tests. */
    QHash<QString, PendingCall> m_pending;
    quint64 m_callSerial = 0;
    /** The connection whose message handle() answers; empty for the tests. */
    QString m_connectionKey;

    std::unique_ptr<QTemporaryDir> m_dir;
    QLocalServer *m_server = nullptr;
    QString m_token;
    QString m_error;
    QHash<QLocalSocket *, bool> m_authorized;
    std::function<WhaleAiContext()> m_contextProvider;
    WhaleAiViewActions m_viewActions;
};

#endif
