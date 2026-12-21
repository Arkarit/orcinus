/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#ifndef ORCINUS_AITOOL_H
#define ORCINUS_AITOOL_H

#include "orcinus/orcinusplugins_export.h"

#include <QJsonObject>
#include <QObject>
#include <QSharedDataPointer>
#include <QString>
#include <QStringList>

#include <memory>

namespace Orcinus
{
class AiToolInfoData;
class AiToolCallPrivate;

/**
 * @brief Describes a tool that a WindowExtension offers to the AI agent of the window.
 *
 * Orcinus offers the tool to the agent of the AI panel through its MCP server, under the name
 * "<pluginId>__<id>", and with a description that names the plugin. Whether the agent may use it
 * is the user's choice per tool (page "Plugins" of the settings): "Can use", "Ask" (Orcinus asks
 * in the AI panel before each call) or "Do not use" (the agent does not see the tool).
 */
class ORCINUSPLUGINS_EXPORT AiToolInfo
{
public:
    /** What a tool does; it decides the default permission and what the user is shown. */
    enum class Kind {
        /** Only reads, e.g. the status of a repository. Default permission: Allowed. */
        Read,
        /** Changes something on this computer, e.g. a commit. Default permission: Ask. */
        LocalChange,
        /** Reaches other computers, e.g. a push. Default permission: Ask. */
        Remote,
    };

    /** Whether the agent may use a tool. */
    enum class Permission {
        /** "Can use": the agent uses it without asking. */
        Allowed,
        /** "Ask": Orcinus asks the user before each call. */
        Ask,
        /** "Do not use": the agent does not see the tool. */
        Denied,
    };

    /**
     * @param id Unique within the extension, only of a–z, 0–9 and "_", at most 40 characters;
     *        the user's permission is stored under it, so keep it stable. Tools with another id
     *        are left out.
     * @param title A short title for the user and the agent, e.g. "Show the changes"; English
     *        or translated.
     * @param description What the tool does and returns, for the agent, in English.
     */
    AiToolInfo(const QString &id, const QString &title, const QString &description, Kind kind);
    AiToolInfo(const AiToolInfo &other);
    AiToolInfo &operator=(const AiToolInfo &other);
    ~AiToolInfo();

    QString id() const;
    QString title() const;
    QString description() const;
    Kind kind() const;

    /**
     * The arguments as the "properties" of a JSON schema, e.g.
     * {"path": {"type": "string", "description": "..."}}. Orcinus checks the types string,
     * number, integer, boolean, array and object before calling the tool. Default: none.
     */
    QJsonObject properties() const;
    void setProperties(const QJsonObject &properties);

    /** The names of the properties that must be given. Default: none. */
    QStringList required() const;
    void setRequired(const QStringList &required);

    /**
     * The permission the tool has until the user chooses one. Only a stricter permission than
     * the one of its kind (see Kind) is used, e.g. Denied for a forced push.
     */
    Permission defaultPermission() const;
    void setDefaultPermission(Permission permission);

    /** @return The default permission of tools of the kind @p kind. */
    static Permission defaultPermission(Kind kind);

private:
    QSharedDataPointer<AiToolInfoData> d;
};

/**
 * @brief One call of an AI tool, given to WindowExtension::callAiTool().
 *
 * Orcinus creates and owns it. The extension answers it once, at once or later, with finish() or
 * fail(); the window stays usable meanwhile. Orcinus deletes the call after the answer or after
 * cancelled() (with deleteLater()), so keep it in a QPointer when answering later.
 */
class ORCINUSPLUGINS_EXPORT AiToolCall : public QObject
{
    Q_OBJECT

public:
    /** Used by Orcinus. */
    AiToolCall(const QString &toolId, const QJsonObject &arguments, QObject *parent = nullptr);
    ~AiToolCall() override;

    /** The id of the tool, as in AiToolInfo::id(). */
    QString toolId() const;

    /** The arguments; the required ones are there and have the types of the schema. */
    QJsonObject arguments() const;

    /** @return True after finish(), fail() or cancel(). */
    bool isDone() const;

    /**
     * Answers the call with @p result, which the agent reads as JSON.
     * @param notice An optional line for the conversation in the AI panel (translated), when the
     *        call changed something the user should know about, e.g. "Committed 3 files".
     */
    void finish(const QJsonObject &result, const QString &notice = QString());

    /** Answers the call with an error; @p message tells the agent why (English). */
    void fail(const QString &message);

    /** Used by Orcinus: the call is not wanted any more. Emits cancelled(). */
    void cancel();

Q_SIGNALS:
    /** The agent gave up the call, or the conversation ended; an answer is ignored now. */
    void cancelled();

    /** Used by Orcinus: emitted once by finish() and fail(). */
    void done(const QJsonObject &result, bool error, const QString &notice);

private:
    const std::unique_ptr<AiToolCallPrivate> d;
};

}

#endif
