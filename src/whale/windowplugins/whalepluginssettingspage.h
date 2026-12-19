/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef WHALEPLUGINSSETTINGSPAGE_H
#define WHALEPLUGINSSETTINGSPAGE_H

#include "settings/settingspagebase.h"

class DolphinMainWindow;
class KMessageWidget;
class KPluginWidget;

/**
 * @brief Settings → Plugins (#35, D8): enables and disables plugin modules and view plugins.
 *
 * The list shows the compatible plugins of "orcinus/plugins" and "orcinus/views"; plugins built
 * for another API version are listed below it with the reason. Changes take effect after a
 * restart. Plugins with settings have a button "Configure…". Dolphin's version control plugins stay on the Context Menu page.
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

    /** Opens the settings of the plugin @p pluginId, if it is loaded and has some. */
    void configurePlugin(const QString &pluginId);

Q_SIGNALS:
    /** The settings of the panel in the dock widget @p dockName are wanted. */
    void panelSettingsRequested(const QString &dockName);

private:
    DolphinMainWindow *const m_window;
    KPluginWidget *m_pluginWidget;
    KMessageWidget *m_restartMessage;
};

#endif
