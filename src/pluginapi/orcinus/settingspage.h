/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#ifndef ORCINUS_SETTINGSPAGE_H
#define ORCINUS_SETTINGSPAGE_H

#include "orcinus/orcinusplugins_export.h"

#include <QWidget>

#include <memory>

namespace Orcinus
{
class SettingsPagePrivate;

/**
 * @brief The settings of a plugin or of one of its panels, shown in Orcinus' settings.
 *
 * There are two kinds, both optional:
 * - The settings of the plugin (WindowPlugin::createSettingsPage()) open in a window of their own
 *   with "Configure…" on the page "Plugins". There is room for many, also in tabs.
 * - The settings of a panel (WindowExtension::createPanelSettingsPage()) are shown on the page
 *   "Panels" below the position of the panel. Keep them to the look and the behavior of this
 *   panel; what also matters without the panel belongs to the settings of the plugin.
 *
 * The page shows the current settings when it is created, and it loads and saves them itself.
 * Orcinus provides the buttons OK, Apply, Cancel and Restore Defaults; a page has none of them.
 * Settings apply to all windows: after apply(), the plugin has to update its objects in every one
 * of them, e.g. through a signal of its settings object.
 */
class ORCINUSPLUGINS_EXPORT SettingsPage : public QWidget
{
    Q_OBJECT

public:
    explicit SettingsPage(QWidget *parent = nullptr);
    ~SettingsPage() override;

    /**
     * Saves what the page shows and makes the plugin use it. It may be called without a change.
     */
    virtual void apply() = 0;

    /**
     * Shows the default values. They are saved only with the next apply().
     */
    virtual void restoreDefaults() = 0;

Q_SIGNALS:
    /**
     * Has to be emitted when the user changes something on the page: it enables "Apply".
     */
    void changed();

private:
    const std::unique_ptr<SettingsPagePrivate> d;
};

}

#endif
