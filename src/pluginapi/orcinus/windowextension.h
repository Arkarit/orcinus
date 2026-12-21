/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#ifndef ORCINUS_WINDOWEXTENSION_H
#define ORCINUS_WINDOWEXTENSION_H

#include "orcinus/aitool.h"
#include "orcinus/orcinusplugins_export.h"
#include "orcinus/panelinfo.h"

#include <QList>
#include <QObject>
#include <QString>

#include <memory>

class QAction;
class QWidget;

namespace Orcinus
{
class Panel;
class SettingsPage;
class WindowContext;
class WindowExtensionPrivate;

/**
 * @brief What a plugin adds to one main window: panels, actions and tools for the AI agent.
 *
 * Created by WindowPlugin::createExtension() for each main window. Orcinus asks for the panels
 * and actions once, right after creating the extension.
 */
class ORCINUSPLUGINS_EXPORT WindowExtension : public QObject
{
    Q_OBJECT

public:
    /**
     * @param context The window's interface. It outlives the extension.
     */
    explicit WindowExtension(WindowContext *context, QObject *parent = nullptr);
    ~WindowExtension() override;

    /**
     * @return The panels this extension offers. Each one becomes a dock widget with an entry in
     *         the Panels menu (and in Configure Shortcuts). It is hidden until the user shows it
     *         (Orcinus then remembers it with the window's layout); only then createPanel() is
     *         called. The default implementation returns no panels.
     */
    virtual QList<PanelInfo> panels() const;

    /**
     * Creates the panel with the ID @p id from panels(), when it is shown for the first time.
     * Orcinus takes the ownership of the panel. The default implementation returns nullptr.
     */
    virtual Panel *createPanel(const QString &id);

    /**
     * Creates the page with the settings of the panel with the ID @p id from panels(); see
     * SettingsPage. The panel need not exist yet. Orcinus owns the page. It may be destroyed after
     * this extension, so it must not use the extension, its context or its panels.
     * The default implementation returns nullptr: the panel has no settings.
     */
    virtual SettingsPage *createPanelSettingsPage(const QString &id, QWidget *parent);

    /**
     * @return The window actions of this extension, e.g. "Pull" or "Push". The extension owns
     *         them and keeps their enabled state up to date (e.g. from WindowContext::urlChanged()).
     *
     *         Each action needs an objectName(), unique within the extension: it is the action's
     *         ID for shortcuts and toolbars. Orcinus registers the action in the window's action
     *         collection as "plugin_<pluginId>_<objectName>", which also becomes its new
     *         objectName(); actions() is asked once, so a plugin should keep its own pointers. Its
     *         shortcut() is the default shortcut, which the user can change. Separators
     *         (QAction::isSeparator()) are only used in the menu. Actions with a menu() show it
     *         as a submenu. The default implementation returns no actions.
     */
    virtual QList<QAction *> actions() const;

    /**
     * @return The title of a menu of its own in the menu bar, before "Settings", that holds
     *         actions() in their order (e.g. "&Git"), or an empty string for no menu. Without a
     *         menu the actions are only available in toolbars and through shortcuts.
     *         The default implementation returns an empty string.
     */
    virtual QString menuTitle() const;

    /**
     * @return The tools this extension offers to the AI agent of the window, see AiToolInfo.
     *         Orcinus asks again after aiToolsChanged(). The window's actions() are never
     *         available to agents; offer what an agent may do here instead.
     *         The default implementation returns no tools.
     */
    virtual QList<AiToolInfo> aiTools() const;

    /**
     * Runs the tool @p call->toolId() from aiTools(); see AiToolCall. Orcinus calls it only when
     * the user allows the tool (and confirmed this call, if they want to be asked), and checks
     * the arguments against the schema first. The call has to be answered, also on wrong
     * arguments. Agents run without the user watching each step: check what a call would
     * reach, e.g. that a path is inside the repository.
     * The default implementation fails the call.
     */
    virtual void callAiTool(AiToolCall *call);

Q_SIGNALS:
    /** aiTools() changed, e.g. because a tool needs a repository and the window left it. */
    void aiToolsChanged();

protected:
    WindowContext *context() const;

private:
    const std::unique_ptr<WindowExtensionPrivate> d;
};

}

#endif
