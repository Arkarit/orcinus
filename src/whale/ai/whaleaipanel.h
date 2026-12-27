/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef WHALEAIPANEL_H
#define WHALEAIPANEL_H

#include "panels/panel.h"
#include "whaleacpsession.h"
#include "whaleaiagents.h"
#include "whaleaicontext.h"
#include "whaleaiconversationstore.h"
#include "whaleaimcpserver.h"
#include "whaleaimemory.h"

#include <functional>
#include <memory>
#include <optional>

#include <QPointer>
#include <QSet>

class KBusyIndicatorWidget;
class KMessageWidget;
class QLockFile;
class QAction;
class QCheckBox;
class QComboBox;
class QImage;
class QLabel;
class QMenu;
class QPlainTextEdit;
class QPushButton;
class QSplitter;
class QStackedWidget;
class QTimer;
class QTreeWidget;
class QToolButton;
class WhaleAiContextChips;
class WhaleAiLocalLease;
class WhaleAiTranscript;

/**
 * @brief The AI panel (AI3): a conversation with an ACP agent, next to the files.
 *
 * Above: the agent (from the "AI Agents" settings), "New Conversation", what the session runs
 * with (model, context), so the user sees where prompts go, and the permission bar: the agent's
 * modes (AI5b), offered from the last conversation before one runs. In the middle the transcript,
 * below the input: Enter sends, Shift+Enter starts a new line; while the agent works, the send
 * button stops it (as does Escape).
 *
 * The agent is started with the first prompt, in the folder of the active view (the home
 * folder for non-local locations). Hiding the panel keeps the conversation; it ends with
 * "New Conversation", when another agent is chosen, or when the panel goes. If the agent
 * fails, the next prompt starts it again in a new conversation.
 *
 * Without agents, the panel offers to set them up (configureRequested()). Before anything else,
 * it shows the disclaimer until the user accepts it (WhaleAiDisclaimer, AI5f).
 *
 * Before the first message goes out, the conversation is switched to the agent's start mode:
 * the one the user chose last for it, otherwise its read-only mode (AI5). If that fails, or the
 * agent has no read-only mode Orcinus knows, the message waits until the user picks a mode
 * (chooseMode()). Every change of the mode is noted in the transcript.
 *
 * Each message carries the context of the window (AI4): the folder, the selection and the
 * other split view, shown as removable chips above the input, plus files dropped onto the
 * input. The transcript notes what went along.
 *
 * See .privatedoc/ai-support-plan.md.
 */
class WhaleAiPanel : public Panel
{
    Q_OBJECT

public:
    explicit WhaleAiPanel(QWidget *parent = nullptr);
    ~WhaleAiPanel() override;

    /** Reloads the agents (after the settings changed). */
    void readSettings() override;

    /**
     * Puts @p text into the input field after what is there (a plugin's request, #35, P4d) and
     * gives it the focus; the user sends it.
     */
    void addToInput(const QString &text);

    /** Sends @p text as if the user typed it. @return False if it is empty or no agent is set up. */
    bool sendPrompt(const QString &text);
    /** Stops the agent's current turn. */
    void stop();
    /** Ends the conversation and clears the transcript. */
    void newConversation();
    /** Puts back what the agent changed lastingly in this conversation (AI9e). */
    void undoAgentChanges();

    /**
     * Switches the conversation to the mode @p value and remembers it as the start mode of the
     * agent. A message that waits for a mode goes out once the agent took it. Without a
     * conversation, only the start mode is stored.
     */
    void chooseMode(const QString &value);
    /**
     * Switches the agent to the model @p value (the Model list, #45), or lets the next conversation
     * start with it while none runs. New conversations of this agent then start with it too.
     */
    void chooseModel(const QString &value);
    /** @return True while a message waits until the user picks a mode. */
    bool isWaitingForMode() const;

    /** @return The id of the chosen agent. */
    QString agentId() const;
    void setAgentId(const QString &id);

    WhaleAcpSession *session() const;
    WhaleAiTranscript *transcript() const;
    /** @return The id of the conversation being saved (AI14); empty before the first message. */
    QString conversationId() const;
    /**
     * Shows the saved conversation @p id instead of the current one (AI14b), which ends (it is
     * saved). Not while the agent works. @return False if it cannot be opened.
     */
    bool openConversation(const QString &id);
    /**
     * AI18: shows the conversation of the last time again, once the panel is visible; only from
     * its file, no agent starts. Not if the user does not want it, or another window has it.
     */
    void reopenLastConversation();
    /** @return The id of the opened saved conversation while it shows (AI14b); empty otherwise. */
    QString openedConversationId() const;
    /** @return Where images pasted into the input are kept. */
    static QString pastedImagesFolder();
    /** @return Whether the next message continues the opened conversation with its agent (AI14c). */
    bool canResumeOpened() const;
    /** @return The conversation the panel shows as it would be saved now (AI15); nothing if none. */
    std::optional<WhaleAiConversation> shownConversation() const;
    /** The agent the agent proposed (AI11), waiting for the user's Add… or Discard; nothing otherwise. */
    std::optional<WhaleAiAgent> proposedAgent() const;
    /** Adds the proposed agent as @p agent (what the user confirmed in the dialog). For the tests and the bar. */
    void addProposedAgent(const WhaleAiAgent &agent);
    WhaleAiContextChips *contextChips() const;

    /**
     * A canvas tool asks the agent (orcinus.askAgent()): the request waits in a bar until the
     * user sends it, edits it in the input or discards it; nothing goes to the agent without
     * the user. Sent, it is an ordinary message of the conversation (its mode, its context),
     * marked for the agent as written by the tool and confirmed by the user. @p done gets
     * "sent", "edited" or "discarded"; it is not called when @p owner (the tool) goes first,
     * which takes the request back. @return An error, empty when the request is shown.
     */
    QString offerToolRequest(const QString &toolName, const QString &text, QObject *owner, const std::function<void(const QString &answer)> &done);
    /** @return The text of the tool request waiting in the bar; empty without one. */
    QString toolRequest() const;
    /** @return The message the agent gets for the request @p text of the tool @p toolName. */
    static QString toolRequestPrompt(const QString &toolName, const QString &text);

    /**
     * Sets where the context of a message comes from (the window). Without one, the context is
     * the panel's folder.
     */
    void setContextProvider(const std::function<WhaleAiContext()> &provider);
    /** Asks the provider again (the window's folder, selection or split changed). */
    void refreshContext();
    /** The tools of the window plugins changed (#35, P4): tells the agent. */
    void notifyToolsChanged();
    /** What the agent may do in the window through the back channel (AI6c). */
    void setViewActions(const WhaleAiViewActions &actions);
    /** What the window lets the back channel do; for the tests. */
    const WhaleAiViewActions &viewActions() const
    {
        return m_viewActions;
    }

Q_SIGNALS:
    /** The user wants to set up agents. */
    void configureRequested();
    /**
     * The agent asks for permission while the panel is hidden: an agent that waits unseen
     * looks hung, so the window shows the panel again.
     */
    void attentionRequested();
    /** A local file or folder in an answer was clicked. */
    void localUrlActivated(const QUrl &url);
    /** The user started a new conversation: what belonged to the old one goes (the canvas, CV1). */
    void conversationCleared();

protected:
    bool urlChanged() override;
    /** Claims Copy, Cut and Paste before the window's actions, which act on files (#39). */
    bool event(QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    /** @return @p actions, giving the focus back to the input if it had it (the user is typing). */
    WhaleAiViewActions keepingInputFocus(const WhaleAiViewActions &actions);
    /** @return Why @p what ("... cannot be ...") is refused in the read-only mode, or empty if not in it. */
    QString readOnlyRefusal(const QString &what) const;
    /** Shows a permission request and asks for attention. */
    void showPermissionRequest(const WhaleAcpPermissionRequest &request);
    /** Asks the user about a call of a plugin's tool (#35, P4c). @return What takes the question back. */
    std::function<void()> askAboutPluginTool(const WhaleAiPluginTool &tool, const QJsonObject &arguments, const std::function<void(bool)> &answer);
    void answerPluginQuestion(const QString &key, const QString &optionId);

    struct PluginQuestion {
        WhaleAiPluginTool tool;
        std::function<void(bool)> answer;
    };
    QHash<QString, PluginQuestion> m_pluginQuestions;
    int m_pluginQuestionSerial = 0;
    /** A line in the transcript about what the agent did in the window (hidden with the Actions filter). */
    void addActionNotice(const QString &text, const QString &toolTip = QString());
    /** See WhaleAiViewActions::activePane. */
    int activePane() const;
    /** Where the user is: from the provider, else the panel's folder. */
    WhaleAiContext currentContext() const;
    /** Answers a request for one of our own tools (AI6c). */
    bool answerOwnToolRequest(const WhaleAcpPermissionRequest &request);
    void fillAgents(const QString &preferredId);
    /** list_agents and propose_agent (AI11): the agent may read the agents and propose one; list_local_models (AI12). */
    QList<WhaleAiWindowTool> agentTools();
    /** AI16c: remember, forget, list_memories. */
    QList<WhaleAiWindowTool> memoryTools();
    /** set_conversation_title: the agent names the conversation (unless the user did). */
    QList<WhaleAiWindowTool> conversationTools();
    /** What the back channel of a new session may do: without the memory tools while memory is off. */
    WhaleAiViewActions sessionActions();
    friend class WhaleAiPanelTest;
    /** "/remember [global] text" in the input (AI16e). @return Whether it was kept. */
    bool rememberByUser(const QString &text, bool global);
    /** A button of a memory note in the transcript (Forget, Keep, Discard, Undo). */
    void memoryButtonClicked(const QString &key, const QString &buttonId);
    /** Shows the saved conversation @p id; @p byUser also goes to its folder and into the input. */
    bool showConversation(const QString &id, bool byUser);
    /** Makes this window the one that continues @p id (empty: none). @return False if another one is. */
    bool claimConversation(const QString &id);
    bool holdsConversation(const QString &id) const;
    /** Asks the agent to go on with what the end of Orcinus interrupted (AI18). */
    void continueInterrupted();
    /**
     * Sends @p text; with @p toolName as the request of that canvas tool (never a command or
     * /remember), shown as the user's message with its origin.
     */
    bool send(const QString &text, const QString &toolName);
    /** Ends the tool request and tells the tool @p answer; nothing is told without one. */
    void endToolRequest(const QString &answer);
    void showProposal(const WhaleAiAgent &agent);
    /** Add… of the proposal bar: the agent dialog, filled in, for the user to edit and confirm. */
    void reviewProposal();
    /** The disclaimer until it is accepted (AI5f), then the setup without agents, else the chat. */
    void updatePage();
    void agentChosen();
    /** @return The local folder of the view, empty if it shows none. */
    QString viewFolder() const;
    /**
     * Chooses the agent last used in the folder of the view (or above it), if the folder has
     * another one than the folder before and no conversation is shown; a choice of the user stays
     * as long as the folders have the same agent.
     */
    void followFolderAgent();
    bool startSession();
    /**
     * Ends the conversation. Its local model goes after the grace period (a new conversation or
     * a restart of the same agent likely follows), or at once with @p freeLocalModelNow (AI12f:
     * another agent, the panel or the window closed).
     */
    void endSession(bool freeLocalModelNow = false);
    /** The panel was closed: the agent of a local model is stopped to free it (AI12f). */
    void freeHiddenLocalModel();
    /** How long a closed panel waits before it frees its local model (setting per provider). */
    int hiddenDelayMs() const;
    /** Shows Orcinus' own greeting at the top of an empty conversation. */
    void greet();
    /** The suggestions button over the input: only for a new conversation while the input is empty. */
    /** Fills the suggestions menu in the conversation language. */
    void fillSuggestions(QMenu *menu);
    void updateSuggestions();
    /** Shows the commands matching the input while it starts with "/" (AI17b). */
    void updateCommands();
    /** Puts the current command of the list into the input. */
    void completeCommand();
    /** @return The PNG file @p image was saved as (pasted into the input), empty if it failed. */
    QString savePastedImage(const QImage &image);
    /** Puts @p text into the input, the cursor at its end; nothing is sent. */
    void insertSuggestion(const QString &text);
    void sendPending();
    void applyStartMode();
    void requestMode(const QString &value, bool byUser);
    void modeSet(const QString &id, const QString &value, const QString &error);
    void blockForMode(const QString &message);
    void noteModeChange();
    QString modeName(const QString &value) const;
    /** @return The model the next conversation starts with; empty: the one of the agent. */
    QString nextModel() const;
    /** Sets the model of the starting conversation, then the start mode: modes may depend on it. */
    void applyStartModel();
    void requestModel(const QString &value, bool byUser);
    void modelSet(const QString &id, const QString &value, const QString &error);
    void noteModelChange();
    QString modelName(const QString &value) const;
    /** What the user picked before the start belongs to this agent and opened conversation. */
    QString modelPickContext() const;
    void updateState();
    /** Shows the busy spinner while the model loads or the agent starts or works (AI13f). */
    void updateBusy();
    /** The start/unload button of an agent with a local model (AI13f). */
    void updateModelButton();
    void toggleLocalModel();
    void updateSessionInfo();
    void openLink(const QString &link);
    void updateModes();
    void updateModels();
    /** AI14: a new saved conversation from the next entry on, of the session that starts. @return Its id. */
    QString beginConversation(const WhaleAiAgent &agent, const QString &folder);
    /** Saves the conversation now (if it has a message of the user and saving is on). */
    void saveConversation();
    /** The menu of the saved conversations: the latest ones and "Show All…". */
    void fillConversationsMenu();
    void showAllConversations();

    QStackedWidget *m_stack = nullptr;
    QComboBox *m_agents = nullptr;
    KMessageWidget *m_proposalBar = nullptr;
    KMessageWidget *m_interruptedBar = nullptr; ///< AI18
    QAction *m_continueInterrupted = nullptr;
    std::optional<WhaleAiAgent> m_proposal;
    KMessageWidget *m_toolRequestBar = nullptr; ///< a canvas tool's request for the agent, until the user answers
    QAction *m_toolRequestSend = nullptr;
    /** What the tool request bar stands for. */
    struct ToolRequest {
        QString toolName;
        QString text;
        std::function<void(const QString &answer)> done;
        QMetaObject::Connection ownerGone;
    };
    std::optional<ToolRequest> m_toolRequest;
    QToolButton *m_newConversation = nullptr;
    QToolButton *m_undoChanges = nullptr; ///< "Undo the agent's changes" (AI9e)
    QToolButton *m_conversationsButton = nullptr; ///< the saved conversations (AI14b)
    QMenu *m_conversationsMenu = nullptr;
    QLabel *m_sessionInfo = nullptr;
    QComboBox *m_modes = nullptr;
    QLabel *m_modelsLabel = nullptr;
    QComboBox *m_models = nullptr; ///< only shown if the agent offers more than one model
    WhaleAiTranscript *m_transcript = nullptr;
    QPlainTextEdit *m_input = nullptr;
    QToolButton *m_stop = nullptr;
    QPushButton *m_suggestions = nullptr; ///< prompts to start with, over the input
    QTreeWidget *m_commands = nullptr; ///< the commands while the input starts with "/" (AI17b)
    bool m_commandsDismissed = false; ///< Escape closed the list until the "/" goes
    bool m_sessionAnswered = false; ///< the agent finished a turn, so it told its commands
    bool m_fresh = false; ///< a new conversation, nothing sent or opened yet
    QSplitter *m_inputSplitter = nullptr;
    bool m_inputSizesSet = false;
    bool m_titleChanged = false; ///< the agent named the conversation since it was saved
    QTimer *m_inputHeightTimer = nullptr; ///< saves the input's height a little after the splitter moved
    KBusyIndicatorWidget *m_busy = nullptr;
    QToolButton *m_modelButton = nullptr; ///< start or unload the local model (AI13f)

    QPointer<WhaleAcpSession> m_session;
    QString m_sessionAgentId;
    QString m_folderAgentId; ///< the agent remembered for the folder of the view, as last followed
    bool m_systemPromptSent = false; ///< the system prompt is sent once, with the first message (AI)
    QPointer<WhaleAiMcpServer> m_mcp; ///< the back channel of the conversation (AI6)
    QPointer<WhaleAiLocalLease> m_lease; ///< the local model of the conversation (AI12)
    QString m_localProgress; ///< what the local model is doing while it starts
    QTimer *m_hiddenTimer = nullptr; ///< frees the local model when the panel stays hidden
    QCheckBox *m_showActions = nullptr;
    QCheckBox *m_showTimestamps = nullptr;
    WhaleAiViewActions m_viewActions;
    QString m_pendingPrompt;
    bool m_pendingCommand = false; ///< m_pendingPrompt is a command of the agent and goes alone (AI17a)
    WhaleAiContext m_pendingContext;
    WhaleAiContextChips *m_chips = nullptr;
    std::function<WhaleAiContext()> m_contextProvider;

    enum class ModeState {
        Unknown, ///< the start mode is not set yet
        Applying, ///< waiting for the agent to take m_modeRequest
        Set,
        Blocked, ///< a message waits until the user picks a mode
    };
    ModeState m_modeState = ModeState::Unknown;
    QString m_modeRequest;
    bool m_modeRequestByUser = false;
    QString m_shownMode; ///< the mode the transcript last named

    QString m_modelPick; ///< the model the user picked while no conversation ran
    QString m_modelPickContext; ///< modelPickContext() of that moment
    QString m_startModel; ///< the model the starting conversation is to use; empty: the agent's
    QString m_modelRequest; ///< waiting for the agent to take it
    bool m_modelRequestByUser = false;
    QString m_shownModel; ///< the model the user last saw

    std::optional<WhaleAiConversation> m_conversation; ///< what is saved of the conversation (AI14)
    int m_conversationStart = 0; ///< its first entry in the transcript
    QTimer *m_saveTimer = nullptr;
    std::optional<WhaleAiConversation> m_opened; ///< the saved conversation shown, until the next one starts (AI14b)
    std::unique_ptr<QLockFile> m_conversationLock; ///< of the conversation this window continues (AI18)
    QString m_heldConversation; ///< its id
    QString m_reopenId; ///< to show once the panel is visible (AI18)
    bool m_resumePending = false; ///< the agent is asked to load m_conversation's session; not saved meanwhile (AI14c)
    int m_sessionStart = 0; ///< the first entry of the running session in the transcript
    QString m_resumeMode; ///< the mode the resumed conversation had
    QSet<QString> m_sentNotes; ///< the notes (id and time) the agent of this session got (AI16b)
    QList<WhaleAiNote> m_pendingNotes; ///< the notes that go with the pending prompt
    /** What a memory note in the transcript stands for, until its button is clicked (AI16c). */
    struct MemoryAction {
        enum Type {
            Kept, ///< kept at once (Automatic): Forget
            Proposed, ///< to keep (Manual): Keep, Discard
            Forgotten, ///< forgotten at once (Automatic): Undo
            ToForget, ///< to forget (Manual): Forget, Keep
        } type = Kept;
        WhaleAiNote note;
    };
    QHash<QString, MemoryAction> m_memoryActions;
    int m_memoryKeys = 0;
};

#endif
