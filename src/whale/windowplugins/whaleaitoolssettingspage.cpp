/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "whaleaitoolssettingspage.h"

#include "whaleaitoolpermissions.h"

#include <KLocalizedString>

#include <QComboBox>
#include <QGridLayout>
#include <QLabel>

#include <optional>

WhaleAiToolsSettingsPage::WhaleAiToolsSettingsPage(const QString &pluginId, const QList<Orcinus::AiToolInfo> &tools, QWidget *parent)
    : QWidget(parent)
    , m_pluginId(pluginId)
{
    setObjectName(QStringLiteral("aiToolsPage"));
    auto *grid = new QGridLayout(this);
    grid->setColumnMinimumWidth(0, style()->pixelMetric(QStyle::PM_LayoutLeftMargin));
    grid->setColumnStretch(1, 1);
    int row = 0;

    auto *allLabel = new QLabel(i18nc("@label:listbox", "The AI agent may use the tools of this plugin:"), this);
    m_all = createCombo(QStringLiteral("aiToolsAll"));
    allLabel->setBuddy(m_all);
    grid->addWidget(allLabel, row, 0, 1, 2);
    grid->addWidget(m_all, row++, 2);
    auto *explanation = new QLabel(i18nc("@info",
                                         "Can use: without asking. Ask: you confirm each use in the AI panel. Do not use: the agent does not see "
                                         "the tool."),
                                   this);
    explanation->setWordWrap(true);
    explanation->setEnabled(false); // the usual look of a hint
    grid->addWidget(explanation, row++, 0, 1, 3);
    grid->setRowMinimumHeight(row++, style()->pixelMetric(QStyle::PM_LayoutVerticalSpacing) * 2);

    using Kind = Orcinus::AiToolInfo::Kind;
    const QList<QPair<Kind, QString>> kinds{{Kind::Read, i18nc("@title:group AI tools that only read", "Reads")},
                                            {Kind::LocalChange, i18nc("@title:group AI tools that change something", "Changes on this computer")},
                                            {Kind::Remote, i18nc("@title:group AI tools that reach other computers", "Reaches other computers")}};
    const QStringList kindNames{QStringLiteral("read"), QStringLiteral("local"), QStringLiteral("remote")};
    for (int k = 0; k < kinds.size(); ++k) {
        const Kind kind = kinds.at(k).first;
        const bool any = std::any_of(tools.cbegin(), tools.cend(), [kind](const Orcinus::AiToolInfo &info) {
            return info.kind() == kind;
        });
        if (!any) {
            continue;
        }
        auto *groupLabel = new QLabel(kinds.at(k).second, this);
        QFont bold = groupLabel->font();
        bold.setBold(true);
        groupLabel->setFont(bold);
        QComboBox *groupCombo = createCombo(QStringLiteral("aiToolsGroup_") + kindNames.at(k));
        groupLabel->setBuddy(groupCombo);
        grid->addWidget(groupLabel, row, 0, 1, 2);
        grid->addWidget(groupCombo, row++, 2);
        m_groups.append({kind, groupCombo});
        connect(groupCombo, &QComboBox::activated, this, [this, kind, groupCombo] {
            if (const std::optional<Permission> permission = shown(groupCombo)) {
                setTools(
                    [kind](const ToolRow &tool) {
                        return tool.info.kind() == kind;
                    },
                    *permission);
            }
        });
        for (const Orcinus::AiToolInfo &info : tools) {
            if (info.kind() != kind) {
                continue;
            }
            auto *label = new QLabel(info.title(), this);
            label->setToolTip(info.description());
            QComboBox *combo = createCombo(QStringLiteral("aiTool_") + info.id());
            combo->setToolTip(info.description());
            label->setBuddy(combo);
            grid->addWidget(label, row, 1);
            grid->addWidget(combo, row++, 2);
            showPermission(combo, WhaleAiToolPermissions::permission(m_pluginId, info));
            m_tools.append({info, combo});
            connect(combo, &QComboBox::activated, this, [this] {
                updateSummaries();
                Q_EMIT changed();
            });
        }
        grid->setRowMinimumHeight(row++, style()->pixelMetric(QStyle::PM_LayoutVerticalSpacing) * 2);
    }
    grid->setRowStretch(row, 1);

    connect(m_all, &QComboBox::activated, this, [this] {
        if (const std::optional<Permission> permission = shown(m_all)) {
            setTools(
                [](const ToolRow &) {
                    return true;
                },
                *permission);
        }
    });
    updateSummaries();
}

QComboBox *WhaleAiToolsSettingsPage::createCombo(const QString &objectName)
{
    auto *combo = new QComboBox(this);
    combo->setObjectName(objectName);
    combo->addItem(i18nc("@item:inlistbox permission of an AI tool", "Can use"), int(Permission::Allowed));
    combo->addItem(i18nc("@item:inlistbox permission of an AI tool", "Ask"), int(Permission::Ask));
    combo->addItem(i18nc("@item:inlistbox permission of an AI tool", "Do not use"), int(Permission::Denied));
    // Shown when nothing is chosen: the tools it covers differ.
    combo->setPlaceholderText(i18nc("@item:inlistbox AI tools with different permissions", "Mixed"));
    combo->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    return combo;
}

void WhaleAiToolsSettingsPage::showPermission(QComboBox *combo, Permission permission)
{
    combo->setCurrentIndex(combo->findData(int(permission)));
}

std::optional<WhaleAiToolsSettingsPage::Permission> WhaleAiToolsSettingsPage::shown(const QComboBox *combo)
{
    if (combo->currentIndex() < 0) {
        return std::nullopt;
    }
    return Permission(combo->currentData().toInt());
}

void WhaleAiToolsSettingsPage::setTools(const std::function<bool(const ToolRow &)> &which, Permission permission)
{
    for (const ToolRow &tool : std::as_const(m_tools)) {
        if (which(tool)) {
            showPermission(tool.combo, permission);
        }
    }
    updateSummaries();
    Q_EMIT changed();
}

void WhaleAiToolsSettingsPage::updateSummaries()
{
    auto summary = [this](QComboBox *combo, const std::function<bool(const ToolRow &)> &which) {
        std::optional<Permission> common;
        bool mixed = false;
        for (const ToolRow &tool : std::as_const(m_tools)) {
            if (!which(tool)) {
                continue;
            }
            const std::optional<Permission> permission = shown(tool.combo);
            if (!common) {
                common = permission;
            } else if (permission != common) {
                mixed = true;
            }
        }
        if (mixed || !common) {
            combo->setCurrentIndex(-1);
        } else {
            showPermission(combo, *common);
        }
    };
    for (const auto &[kind, combo] : std::as_const(m_groups)) {
        summary(combo, [kind](const ToolRow &tool) {
            return tool.info.kind() == kind;
        });
    }
    summary(m_all, [](const ToolRow &) {
        return true;
    });
}

void WhaleAiToolsSettingsPage::apply()
{
    for (const ToolRow &tool : std::as_const(m_tools)) {
        if (const std::optional<Permission> permission = shown(tool.combo)) {
            WhaleAiToolPermissions::setPermission(m_pluginId, tool.info, *permission);
        }
    }
    WhaleAiToolPermissions::notify();
}

void WhaleAiToolsSettingsPage::restoreDefaults()
{
    for (const ToolRow &tool : std::as_const(m_tools)) {
        showPermission(tool.combo, tool.info.defaultPermission());
    }
    updateSummaries();
    Q_EMIT changed();
}

#include "moc_whaleaitoolssettingspage.cpp"
