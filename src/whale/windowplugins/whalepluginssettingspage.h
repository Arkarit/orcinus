/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef WHALEPLUGINSSETTINGSPAGE_H
#define WHALEPLUGINSSETTINGSPAGE_H

#include "settings/settingspagebase.h"

#include <KPluginMetaData>

#include <QList>

class DolphinMainWindow;
class KMessageWidget;
class QListWidget;
class QListWidgetItem;
class QStackedWidget;
class WhaleAiToolsSettingsPage;
class QVBoxLayout;

namespace Orcinus
{
class SettingsPage;
}

/**
 * @brief Settings → Plugins (#35, D8): enables, disables and configures plugin modules and view
 * plugins.
 *
 * Built like the page "Panels": the list on the left has the plugins of "orcinus/plugins" and
 * "orcinus/views" with check boxes, the right side shows the selected one with its settings
 * (Orcinus::WindowPlugin::createSettingsPages(), one tab each, and the tab "AI Tools" for a
 * plugin with tools for the AI agent). Plugins built for another API version are in the
 * list as well, with the reason why they are not loaded. Enabling and disabling takes effect
 * after a restart. Dolphin's version control plugins stay on the Context Menu page.
 */
class WhalePluginsSettingsPage : public SettingsPageBase
{
    Q_OBJECT

public:
    /**
     * @param window The window whose panels the settings of a plugin link to.
     */
    explicit WhalePluginsSettingsPage(QWidget *parent = nullptr, DolphinMainWindow *window = nullptr);
    ~WhalePluginsSettingsPage() override;

    void applySettings() override;
    void restoreDefaults() override;

    static QIcon icon();

    /** Selects the plugin @p pluginId. */
    void setCurrentPlugin(const QString &pluginId);

Q_SIGNALS:
    /** The settings of the panel in the dock widget @p dockName are wanted. */
    void panelSettingsRequested(const QString &dockName);

protected:
    void showEvent(QShowEvent *event) override;

private:
    struct PluginEntry {
        KPluginMetaData metaData;
        QListWidgetItem *item = nullptr;
        /** Where the settings go when they are created. */
        QVBoxLayout *layout = nullptr;
        /** The plugin's pages and the tab "AI Tools", in a tab widget if more than one. */
        QWidget *settings = nullptr;
        QList<Orcinus::SettingsPage *> pages = {};
        WhaleAiToolsSettingsPage *aiTools = nullptr;
        bool settingsCreated = false;
        bool settingsModified = false;
    };

    void addPlugin(const KPluginMetaData &metaData, const QString &rejectedReason = QString());
    /** Creates the settings of a plugin when they are needed: they may take a moment to load. */
    void createSettings(int row);

    DolphinMainWindow *const m_window;
    QListWidget *m_list;
    QStackedWidget *m_pages;
    KMessageWidget *m_restartMessage;
    QList<PluginEntry> m_plugins; ///< in the order of the list
};

#endif
