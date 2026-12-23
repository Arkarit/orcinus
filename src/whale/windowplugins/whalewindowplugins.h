/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef WHALEWINDOWPLUGINS_H
#define WHALEWINDOWPLUGINS_H

#include <QList>
#include <QObject>
#include <QPointer>
#include <QString>

class DolphinDockWidget;
class DolphinMainWindow;
class QAction;
class QMenu;
class WhaleWindowContextImpl;
struct WhaleAiPluginTool;

namespace Orcinus
{
class AiToolInfo;
class Panel;
class SettingsPage;
class WindowContext;
class WindowExtension;
}

/**
 * @brief The window plugins of one main window (#35, P3b–P3d): their extensions, panels,
 * actions and menus.
 *
 * DolphinMainWindow calls createExtensions() while it sets up its docks (before setupGUI(), so
 * toolbars and shortcuts find the actions), plugMenus() after setupGUI(), and tearDown() first
 * thing in its destructor.
 */
class WhaleWindowPlugins : public QObject
{
    Q_OBJECT

public:
    explicit WhaleWindowPlugins(DolphinMainWindow *window);
    ~WhaleWindowPlugins() override;

    /**
     * Creates the extensions of all window plugins, their docks (hidden; the saved layout may
     * show them) and registers their actions.
     * @param lockPanels Whether the docks start locked, as the window's own.
     */
    void createExtensions(bool lockPanels);

    /**
     * @return The actions that show and hide the plugins' panels, for the Panels menu.
     */
    QList<QAction *> panelActions() const;

    /**
     * @return A page with the settings of the panel in the dock widget with the object name
     *         @p dockName, or nullptr if it has none or belongs to no plugin.
     */
    Orcinus::SettingsPage *createPanelSettingsPage(const QString &dockName, QWidget *parent) const;

    /**
     * @return The ID of the plugin the panel in the dock widget @p dockName belongs to, or an
     *         empty string.
     */
    QString pluginOfPanel(const QString &dockName) const;

    /** A panel of a window plugin. */
    struct PluginPanel {
        QString pluginId;
        QString panelId;
        DolphinDockWidget *dock;
    };

    /**
     * @return The panels of all window plugins, in the order they were created.
     */
    QList<PluginPanel> pluginPanels() const;

    /**
     * @return The dock widgets with the panels of the plugin @p pluginId.
     */
    QList<DolphinDockWidget *> panelsOfPlugin(const QString &pluginId) const;

    /**
     * @return The AI tools of the extensions (#35, P4) with the user's permissions, for the AI
     *         panel's MCP server. Tools with an invalid or a repeated id are left out.
     */
    QList<WhaleAiPluginTool> aiTools() const;

    /**
     * @return The name of the tool @p toolId of the plugin @p pluginId for the agent:
     *         "<pluginId>__<toolId>", with characters MCP does not allow in the plugin ID
     *         replaced by "_".
     */
    static QString aiToolName(const QString &pluginId, const QString &toolId);

    /** @return Whether @p id is a valid id of an AI tool (see Orcinus::AiToolInfo). */
    static bool isValidAiToolId(const QString &id);

    /**
     * Adds the menus of the extensions to the menu bar, before "Settings".
     */
    void plugMenus();

    /**
     * Destroys panels and extensions while the window is still intact.
     */
    void tearDown();

    /**
     * @return The extensions, for tests.
     */
    QList<Orcinus::WindowExtension *> extensions() const;

    /**
     * @return The context given to the extensions, for tests; nullptr without window plugins.
     */
    Orcinus::WindowContext *context() const;

Q_SIGNALS:
    /** The AI tools of an extension changed. */
    void aiToolsChanged();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    struct PanelSlot {
        QString pluginId;
        QString panelId;
        Orcinus::WindowExtension *extension;
        DolphinDockWidget *dock;
        Orcinus::Panel *panel = nullptr;
    };
    struct ExtensionEntry {
        QString pluginId;
        Orcinus::WindowExtension *extension;
    };

    void addPanels(const ExtensionEntry &entry, bool lockPanels);
    void addActions(const ExtensionEntry &entry);
    void slotDockVisibilityChanged(PanelSlot *slot, bool visible);
    QAction *settingsMenuAction() const;
    /// Moves the plugins' menus back right before "Settings", after the menu bar was rebuilt.
    void placeMenus();

    DolphinMainWindow *const m_window;
    WhaleWindowContextImpl *m_context = nullptr;
    QList<ExtensionEntry> m_extensions;
    QList<PanelSlot *> m_panels;
    QList<QAction *> m_panelActions;
    QList<QPointer<QMenu>> m_menus;
    bool m_watchingMenuBar = false;
    bool m_placingMenus = false;
    bool m_placeMenusScheduled = false;
};

#endif
