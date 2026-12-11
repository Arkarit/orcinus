/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef WHALEPLUGINSSETTINGSPAGE_H
#define WHALEPLUGINSSETTINGSPAGE_H

#include "settings/settingspagebase.h"

class KMessageWidget;
class KPluginWidget;

/**
 * @brief Settings → Plugins (#35, D8): enables and disables plugin modules and view plugins.
 *
 * The list shows the compatible plugins of "orcinus/plugins" and "orcinus/views"; plugins built
 * for another API version are listed below it with the reason. Changes take effect after a
 * restart. Dolphin's version control plugins stay on the Context Menu page.
 */
class WhalePluginsSettingsPage : public SettingsPageBase
{
    Q_OBJECT

public:
    explicit WhalePluginsSettingsPage(QWidget *parent = nullptr);
    ~WhalePluginsSettingsPage() override;

    void applySettings() override;
    void restoreDefaults() override;

    static QIcon icon();

private:
    KPluginWidget *m_pluginWidget;
    KMessageWidget *m_restartMessage;
};

#endif
