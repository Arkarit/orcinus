/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef WHALEAICONVERSATIONSTORE_H
#define WHALEAICONVERSATIONSTORE_H

#include <QDateTime>
#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QString>

#include <optional>

/**
 * @brief A saved conversation of the AI panel (AI14): what the user saw and what is needed to let
 * the agent continue it (its ACP session id, working folder, mode).
 */
struct WhaleAiConversation {
    /** Who gave the title: only an automatic one follows the messages. */
    enum class TitleSource {
        /** titleFor() the user's messages. */
        Auto,
        /** The agent named the conversation; it may again. */
        Agent,
        /** The user named it; nobody else does then. */
        User,
    };

    /** The longest title, in characters. */
    static constexpr int TitleLength = 80;

    QString id; ///< a UUID, also the file name
    QString title;
    TitleSource titleSource = TitleSource::Auto;
    QDateTime created;
    QDateTime updated;
    QString agentId;
    QString agentName;
    QString commandLine;
    QString localProvider;
    QString localModel;
    QString folder; ///< the agent's working folder
    QString sessionId; ///< the agent's ACP session; empty if it never got one
    QString mode;
    /** The agent had not finished its answer when this was saved: Orcinus was closed or crashed. */
    bool interrupted = false;
    QString model; ///< the agent's model; empty if it offers none (or saved before it was kept)
    QJsonArray entries; ///< WhaleAiTranscript::record()

    /** @return A new conversation with a fresh id, created now. */
    static WhaleAiConversation create();
    /**
     * @return The automatic title for @p entries (WhaleAiTranscript::record()): the user's
     *         messages one after the other (" · " between them, lines as spaces), at most 80
     *         characters. A greeting alone says little; what follows it does.
     */
    static QString titleFor(const QJsonArray &entries);

    QJsonObject toJson() const;
    /**
     * @return Nothing if @p object is no conversation (or a newer format). One saved before
     *         titles had a source gets titleFor() its entries.
     */
    static std::optional<WhaleAiConversation> fromJson(const QJsonObject &object);

    bool operator==(const WhaleAiConversation &other) const = default;
};

/**
 * @brief The saved conversations: one JSON file each in a folder (by default
 * `~/.local/state/orcinus/conversations`, beside the other AI state).
 */
class WhaleAiConversationStore
{
public:
    /** @p folder empty: defaultFolder(). */
    explicit WhaleAiConversationStore(const QString &folder = QString());

    static QString defaultFolder();
    QString folder() const;

    /** Writes @p conversation (atomically). */
    bool save(const WhaleAiConversation &conversation) const;
    std::optional<WhaleAiConversation> load(const QString &id) const;
    /** @return All saved conversations, newest first; with @p withEntries false without their entries. */
    QList<WhaleAiConversation> list(bool withEntries = false) const;
    bool remove(const QString &id) const;
    /** Deletes those not updated within @p days (0: keeps all). @return How many went. */
    int prune(int days) const;

    /** Remembers @p id (empty: none) as the conversation to reopen at the next start. */
    void setLast(const QString &id) const;
    /** @return The conversation remembered with setLast(); it may be gone meanwhile. */
    QString last() const;
    /** @return The lock file for @p id: the window that holds it is the one that continues the conversation. */
    QString lockFileOf(const QString &id) const;

private:
    QString fileOf(const QString &id) const;

    QString m_folder;
};

#endif
