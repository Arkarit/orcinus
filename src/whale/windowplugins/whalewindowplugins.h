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

class DolphinDockWidget;
class DolphinMainWindow;
class QAction;
class QMenu;
class WhaleWindowContextImpl;

namespace Orcinus
{
class Panel;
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
