/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#ifndef ORCINUS_WINDOWPLUGIN_H
#define ORCINUS_WINDOWPLUGIN_H

#include "orcinus/orcinusplugins_export.h"

#include <QList>
#include <QObject>

#include <memory>

class QWidget;

namespace Orcinus
{
class SettingsPage;
class WindowContext;
class WindowExtension;
class WindowPluginPrivate;

/**
 * @brief Entry point of a plugin that adds panels and actions to Orcinus' main windows.
 *
 * A plugin module in the namespace "orcinus/plugins" registers a subclass with its
 * KPluginFactory (e.g. K_PLUGIN_CLASS_WITH_JSON). Its metadata must contain
 * "X-Orcinus-PluginApi" (the API version, see orcinus/version.h) and should contain
 * "KPlugin": {"EnabledByDefault": true}, otherwise the user has to enable the plugin first
 * (Settings → Plugins).
 *
 * The same factory may also register a KVersionControlPlugin (Dolphin's version control
 * plugin API, <Dolphin/KVersionControlPlugin>): Orcinus then uses it for the states of the
 * items and the context menu, under the same enable switch.
 *
 * Orcinus creates one instance per process, when the first main window is set up, and keeps it
 * until it quits. Plugins are loaded at startup only; enabling or disabling one takes effect
 * after a restart.
 */
class ORCINUSPLUGINS_EXPORT WindowPlugin : public QObject
{
    Q_OBJECT

public:
    explicit WindowPlugin(QObject *parent = nullptr);
    ~WindowPlugin() override;

    /**
     * Is called once for every main window, after Orcinus' own panels and actions have been
     * created and before its menus and toolbars are built, so that toolbars and shortcuts can
     * refer to the extension's actions.
     *
     * @param context The window's interface for the extension. It outlives the extension.
     * @return The extension for this window, or nullptr if the plugin adds nothing to it.
     *         Orcinus owns the extension and destroys it before the window.
     */
    virtual WindowExtension *createExtension(WindowContext *context) = 0;

    /**
     * @return Whether the plugin has settings for the page "Plugins" of Orcinus' settings. The default implementation returns false.
     */
    virtual bool hasSettings() const;

    /**
     * Creates the pages with the settings of the plugin when the user looks at them; see
     * SettingsPage. Each page becomes a tab with its title(), in this order; Orcinus adds the tab
     * "AI Tools" at the end if the plugin offers tools to the AI agent. Is called only if
     * hasSettings() is true. Orcinus owns the pages. The default implementation returns none.
     */
    virtual QList<SettingsPage *> createSettingsPages(QWidget *parent);

private:
    const std::unique_ptr<WindowPluginPrivate> d;
};

}

#endif
