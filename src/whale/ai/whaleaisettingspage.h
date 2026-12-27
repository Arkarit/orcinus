/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef WHALEAISETTINGSPAGE_H
#define WHALEAISETTINGSPAGE_H

#include "settings/settingspagebase.h"
#include "whaleaiagents.h"
#include "whaleaiagenttest.h"

#include <QHash>

class QCheckBox;
class QComboBox;
class QIcon;
class QLabel;
class QListWidget;
class QMenu;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class WhaleAiMemoryWidget;
class QStackedWidget;

/**
 * @brief The "AI Agents" page of the settings dialog (AI2).
 *
 * The agents the AI panel can talk to: add a known one (Claude, Codex, OpenCode, as found on
 * this system) or any other program that speaks ACP, edit, remove, choose the default, and test
 * one: it is started without a prompt and shows what it reports, or why it does not work.
 *
 * Nothing is sent anywhere before the user writes in the AI panel. "Defaults" leaves the
 * agents alone: they are the user's data, like the profiles.
 */
class WhaleAiSettingsPage : public SettingsPageBase
{
    Q_OBJECT

public:
    explicit WhaleAiSettingsPage(QWidget *parent = nullptr);
    ~WhaleAiSettingsPage() override;

    void applySettings() override;
    void restoreDefaults() override;

    /** @return The agents as shown, not applied yet. */
    QList<WhaleAiAgent> agents() const;
    QString defaultAgentId() const;

    /** For tests: where the known agents are looked for (empty: PATH). */
    void setPresetSearchPaths(const QStringList &paths);
    /** Where the local models are looked for (AI12); for the tests. */
    void setLocalModelOptions(const WhaleAiLocalModels::Options &options);
    /** For tests: how long the test waits for the agent. */
    void setTestTimeout(int milliseconds);

    /**
     * @return The text of a test result, as the page shows it (rich text). A valid @p loginHint
     *         replaces the agent's own ways to log in.
     */
    static QString resultText(const WhaleAiAgentTest::Result &result, const WhaleAiLoginHint &loginHint = {});

    /** @return The icon of the page in the settings dialog. */
    static QIcon icon();

private:
    void fillList(const QString &currentId);
    void fillAddMenu();
    void updateButtons();
    int currentRow() const;
    void addPreset(const WhaleAiAgentPreset &preset);
    void addCustom();
    /** Add ▸ Local Model: an agent for a model of @p provider (LM Studio, Strata), run by OpenCode (AI12, AI13). */
    void addLocalModel(const QString &provider);
    void editCurrent();
    void removeCurrent();
    /** Moves the selected agent by @p offset rows; the list's order is the agent menu's. */
    void moveCurrent(int offset);
    void makeCurrentDefault();
    void testCurrent();
    void logInInTerminal();
    void setAgentsChanged();
    /** The checkbox that unlocks editing the system prompt (AI); warns before it lets the user in. */
    void toggleEditPrompt(bool edit);

    QList<WhaleAiAgent> m_agents;
    QString m_defaultId;
    QListWidget *m_list = nullptr;
    QMenu *m_addMenu = nullptr;
    QPushButton *m_add = nullptr;
    QPushButton *m_edit = nullptr;
    QPushButton *m_remove = nullptr;
    QPushButton *m_default = nullptr;
    QPushButton *m_up = nullptr;
    QPushButton *m_down = nullptr;
    QPushButton *m_test = nullptr;
    QLabel *m_result = nullptr;
    QPushButton *m_logIn = nullptr;
    WhaleAiAgent m_testedAgent;
    QString m_loginCommand;
    WhaleAiAgentTest *m_tester = nullptr;
    QStringList m_presetSearchPaths;
    WhaleAiLocalModels::Options m_localOptions;
    int m_testTimeout = 30000;

    QStackedWidget *m_pages = nullptr; ///< the disclaimer (AI5f), then the page
    QCheckBox *m_editPrompt = nullptr;
    QPlainTextEdit *m_prompt = nullptr;
    QPushButton *m_resetPrompt = nullptr;
    QHash<QString, QSpinBox *> m_freeDelays; ///< per provider (AI13)
    QCheckBox *m_allowAdmin = nullptr; ///< agents may use pkexec
    QCheckBox *m_followFolderAgents = nullptr; ///< the panel chooses the agent last used in a folder
    QComboBox *m_conversationLanguage = nullptr; ///< empty data: same as Orcinus
    QCheckBox *m_saveConversations = nullptr; ///< AI14
    QCheckBox *m_reopenConversation = nullptr; ///< AI18
    QSpinBox *m_keepConversations = nullptr; ///< days; 0: always
    WhaleAiMemoryWidget *m_memoryWidget = nullptr; ///< AI16e
};

#endif
