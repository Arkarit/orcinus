/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef WHALEAITOOLSSETTINGSPAGE_H
#define WHALEAITOOLSSETTINGSPAGE_H

#include "orcinus/aitool.h"

#include <QList>
#include <QWidget>

#include <functional>
#include <optional>

class QComboBox;

/**
 * @brief The tab "AI Tools" of a plugin on the page "Plugins" (#35, P4c).
 *
 * One choice for all tools of the plugin, then the tools grouped by kind (reads, changes on this
 * computer, reaches other computers), each group and each tool with its own choice: "Can use",
 * "Ask" or "Do not use". A choice that covers tools with different permissions shows "Mixed".
 */
class WhaleAiToolsSettingsPage : public QWidget
{
    Q_OBJECT

public:
    WhaleAiToolsSettingsPage(const QString &pluginId, const QList<Orcinus::AiToolInfo> &tools, QWidget *parent = nullptr);

    /** Saves the choices and tells all windows. */
    void apply();
    /** Shows the default permissions; saved with the next apply(). */
    void restoreDefaults();

Q_SIGNALS:
    void changed();

private:
    using Permission = Orcinus::AiToolInfo::Permission;

    struct ToolRow {
        Orcinus::AiToolInfo info;
        QComboBox *combo;
    };

    QComboBox *createCombo(const QString &objectName);
    static void showPermission(QComboBox *combo, Permission permission);
    /** The permission @p combo shows, if it shows one (not "Mixed"). */
    static std::optional<Permission> shown(const QComboBox *combo);
    void setTools(const std::function<bool(const ToolRow &)> &which, Permission permission);
    /** Shows in the choices for groups and for all what the tools have. */
    void updateSummaries();

    const QString m_pluginId;
    QList<ToolRow> m_tools;
    QComboBox *m_all;
    QList<QPair<Orcinus::AiToolInfo::Kind, QComboBox *>> m_groups;
};

#endif
