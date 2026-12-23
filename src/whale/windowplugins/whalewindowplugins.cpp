/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "whalewindowplugins.h"

#include "dolphindockwidget.h"
#include "dolphinmainwindow.h"
#include "orcinus/aitool.h"
#include "orcinus/panel.h"
#include "orcinus/windowextension.h"
#include "orcinus/windowplugin.h"
#include "whaleaimcpserver.h"
#include "whaleaitoolpermissions.h"
#include "whalepluginregistry.h"
#include "whaleviewdebug.h"
#include "whalewindowcontextimpl.h"

#include <KActionCollection>
#include <KXMLGUIFactory>

#include <QAction>
#include <QEvent>
#include <QMenu>
#include <QMenuBar>
#include <QPointer>
#include <QRegularExpression>
#include <QScopedValueRollback>
#include <QTimer>

namespace
{
QString pluginName(const QString &pluginId, const QString &id)
{
    return QStringLiteral("plugin_%1_%2").arg(pluginId, id);
}
}

WhaleWindowPlugins::WhaleWindowPlugins(DolphinMainWindow *window)
    : QObject(window)
    , m_window(window)
{
}

WhaleWindowPlugins::~WhaleWindowPlugins()
{
    tearDown();
}

void WhaleWindowPlugins::createExtensions(bool lockPanels)
{
    const QList<WhalePluginRegistry::WindowPluginEntry> plugins = WhalePluginRegistry::instance()->windowPlugins();
    if (plugins.isEmpty()) {
        return;
    }

    m_context = new WhaleWindowContextImpl(m_window);
    connect(WhaleAiToolPermissions::instance(), &WhaleAiToolPermissions::changed, this, &WhaleWindowPlugins::aiToolsChanged);
    for (const WhalePluginRegistry::WindowPluginEntry &plugin : plugins) {
        Orcinus::WindowExtension *extension = plugin.plugin->createExtension(m_context);
        if (!extension) {
            continue;
        }
        extension->setParent(this);
        const ExtensionEntry entry{plugin.pluginId, extension};
        m_extensions.append(entry);
        addPanels(entry, lockPanels);
        addActions(entry);
        connect(extension, &Orcinus::WindowExtension::aiToolsChanged, this, &WhaleWindowPlugins::aiToolsChanged);
    }
}

QString WhaleWindowPlugins::aiToolName(const QString &pluginId, const QString &toolId)
{
    static const QRegularExpression notAllowed(QStringLiteral("[^a-z0-9_]"));
    QString plugin = pluginId.toLower();
    plugin.replace(notAllowed, QStringLiteral("_"));
    return plugin + QStringLiteral("__") + toolId;
}

bool WhaleWindowPlugins::isValidAiToolId(const QString &id)
{
    static const QRegularExpression pattern(QStringLiteral("^[a-z0-9][a-z0-9_]{0,39}$"));
    return pattern.match(id).hasMatch() && !id.contains(QLatin1String("__"));
}

QList<WhaleAiPluginTool> WhaleWindowPlugins::aiTools() const
{
    QList<WhaleAiPluginTool> result;
    QStringList seen;
    for (const ExtensionEntry &entry : m_extensions) {
        const QList<Orcinus::AiToolInfo> tools = entry.extension->aiTools();
        for (const Orcinus::AiToolInfo &info : tools) {
            const QString name = aiToolName(entry.pluginId, info.id());
            if (!isValidAiToolId(info.id()) || !WhaleAiMcpServer::isPluginToolName(name) || seen.contains(name)) {
                qCWarning(WhaleViewDebug) << "Ignoring the AI tool" << info.id() << "of the plugin" << entry.pluginId << "(invalid or repeated id)";
                continue;
            }
            seen.append(name);
            WhaleAiPluginTool tool;
            tool.name = name;
            tool.pluginId = entry.pluginId;
            tool.pluginName = WhalePluginRegistry::instance()->pluginName(entry.pluginId);
            tool.info = info;
            tool.permission = WhaleAiToolPermissions::permission(entry.pluginId, info);
            tool.start = [extension = QPointer<Orcinus::WindowExtension>(entry.extension)](Orcinus::AiToolCall *call) {
                if (!extension) {
                    return false;
                }
                extension->callAiTool(call);
                return true;
            };
            result.append(tool);
        }
    }
    return result;
}

void WhaleWindowPlugins::addPanels(const ExtensionEntry &entry, bool lockPanels)
{
    const QList<Orcinus::PanelInfo> panels = entry.extension->panels();
    for (const Orcinus::PanelInfo &info : panels) {
        if (info.id().isEmpty()) {
            qCWarning(WhaleViewDebug) << "Ignoring a panel without ID of the plugin" << entry.pluginId;
            continue;
        }
        const QString name = pluginName(entry.pluginId, info.id());
        auto *dock = new DolphinDockWidget(info.title(), m_window);
        dock->setLocked(lockPanels);
        dock->setObjectName(name);
        dock->setContentsMenuEnabled(true);
        // Until the panel is shown for the first time, it is not created.
        dock->setWidget(new QWidget(dock));

        QAction *toggleAction = dock->toggleViewAction();
        toggleAction->setIcon(info.icon());
        toggleAction->setEnabled(true);
        m_window->actionCollection()->addAction(QStringLiteral("show_%1_panel").arg(name), toggleAction);
        m_window->actionCollection()->setDefaultShortcut(toggleAction, info.defaultShortcut());
        m_panelActions.append(toggleAction);

        m_window->addDockWidget(info.defaultArea(), dock);
        // Hidden until the user opens it; a saved window state that has it open shows it again.
        dock->hide();

        auto *slot = new PanelSlot{entry.pluginId, info.id(), entry.extension, dock};
        m_panels.append(slot);
        // Show and hide events, not QDockWidget::visibilityChanged(): that one reports a dock
        // shown before its first layout as invisible (empty geometry). Docks in a tab group
        // that is not the current one are hidden as well.
        dock->installEventFilter(this);
    }
}

bool WhaleWindowPlugins::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_window->menuBar() && (event->type() == QEvent::ActionAdded || event->type() == QEvent::ActionRemoved)) {
        if (!m_placingMenus && !m_placeMenusScheduled && !m_menus.isEmpty()) {
            m_placeMenusScheduled = true;
            QTimer::singleShot(0, this, &WhaleWindowPlugins::placeMenus);
        }
        return QObject::eventFilter(watched, event);
    }
    if (event->type() == QEvent::Show || event->type() == QEvent::Hide) {
        for (PanelSlot *slot : std::as_const(m_panels)) {
            if (slot->dock == watched) {
                slotDockVisibilityChanged(slot, event->type() == QEvent::Show);
                break;
            }
        }
    }
    return QObject::eventFilter(watched, event);
}

void WhaleWindowPlugins::slotDockVisibilityChanged(PanelSlot *slot, bool visible)
{
    if (visible && !slot->panel) {
        Orcinus::Panel *panel = slot->extension->createPanel(slot->panelId);
        if (!panel) {
            qCWarning(WhaleViewDebug) << "The plugin" << slot->pluginId << "did not create its panel" << slot->panelId;
            return;
        }
        panel->setParent(slot->extension);
        slot->panel = panel;
        QWidget *placeholder = slot->dock->widget();
        slot->dock->setWidget(panel->widget());
        delete placeholder;
    }
    if (!slot->panel) {
        return;
    }
    if (visible) {
        slot->panel->activate();
    } else {
        slot->panel->deactivate();
    }
}

void WhaleWindowPlugins::addActions(const ExtensionEntry &entry)
{
    const QList<QAction *> actions = entry.extension->actions();
    for (QAction *action : actions) {
        if (!action || action->isSeparator()) {
            continue;
        }
        if (action->objectName().isEmpty()) {
            qCWarning(WhaleViewDebug) << "Ignoring an action without objectName() of the plugin" << entry.pluginId << ":" << action->text();
            continue;
        }
        const QList<QKeySequence> shortcuts = action->shortcuts();
        m_window->actionCollection()->addAction(pluginName(entry.pluginId, action->objectName()), action);
        m_window->actionCollection()->setDefaultShortcuts(action, shortcuts);
    }
}

QList<QAction *> WhaleWindowPlugins::panelActions() const
{
    return m_panelActions;
}

Orcinus::SettingsPage *WhaleWindowPlugins::createPanelSettingsPage(const QString &dockName, QWidget *parent) const
{
    for (const PanelSlot *slot : m_panels) {
        if (slot->dock->objectName() == dockName) {
            return slot->extension->createPanelSettingsPage(slot->panelId, parent);
        }
    }
    return nullptr;
}

QString WhaleWindowPlugins::pluginOfPanel(const QString &dockName) const
{
    for (const PanelSlot *slot : m_panels) {
        if (slot->dock->objectName() == dockName) {
            return slot->pluginId;
        }
    }
    return QString();
}

QList<WhaleWindowPlugins::PluginPanel> WhaleWindowPlugins::pluginPanels() const
{
    QList<PluginPanel> result;
    result.reserve(m_panels.size());
    for (const PanelSlot *slot : m_panels) {
        result.append({slot->pluginId, slot->panelId, slot->dock});
    }
    return result;
}

QList<DolphinDockWidget *> WhaleWindowPlugins::panelsOfPlugin(const QString &pluginId) const
{
    QList<DolphinDockWidget *> docks;
    for (const PanelSlot *slot : m_panels) {
        if (slot->pluginId == pluginId) {
            docks.append(slot->dock);
        }
    }
    return docks;
}

QAction *WhaleWindowPlugins::settingsMenuAction() const
{
    if (m_window->guiFactory()) {
        if (auto *settingsMenu = qobject_cast<QMenu *>(m_window->guiFactory()->container(QStringLiteral("settings"), m_window))) {
            return settingsMenu->menuAction();
        }
    }
    return nullptr;
}

void WhaleWindowPlugins::placeMenus()
{
    m_placeMenusScheduled = false;
    QMenuBar *menuBar = m_window->menuBar();
    QAction *before = settingsMenuAction();
    const QList<QAction *> current = menuBar->actions();
    if (!before || !current.contains(before)) {
        return;
    }

    // The wanted order: the menu bar without the plugins' menus, those inserted before "Settings".
    QList<QAction *> ours;
    for (const QPointer<QMenu> &menu : std::as_const(m_menus)) {
        if (menu) {
            ours.append(menu->menuAction());
        }
    }
    QList<QAction *> wanted;
    for (QAction *action : current) {
        if (action == before) {
            wanted.append(ours);
        }
        if (!ours.contains(action)) {
            wanted.append(action);
        }
    }
    if (wanted == current) {
        return;
    }

    const QScopedValueRollback<bool> guard(m_placingMenus, true);
    for (QAction *action : std::as_const(ours)) {
        menuBar->removeAction(action);
    }
    menuBar->insertActions(before, ours);
}

void WhaleWindowPlugins::plugMenus()
{
    // Called again when the window rebuilds its GUI.
    for (const QPointer<QMenu> &menu : std::as_const(m_menus)) {
        delete menu.data();
    }
    m_menus.clear();

    QAction *before = settingsMenuAction();
    if (!m_watchingMenuBar) {
        // KXMLGUI rebuilds the menu bar (Configure Toolbars, the menu bar as a toolbar element);
        // the menus of the plugins then end up after "Help". Put them back each time.
        m_window->menuBar()->installEventFilter(this);
        m_watchingMenuBar = true;
    }
    for (const ExtensionEntry &entry : std::as_const(m_extensions)) {
        const QString title = entry.extension->menuTitle();
        const QList<QAction *> actions = entry.extension->actions();
        if (title.isEmpty() || actions.isEmpty()) {
            continue;
        }
        auto *menu = new QMenu(title, m_window);
        menu->setObjectName(pluginName(entry.pluginId, QStringLiteral("menu")));
        menu->addActions(actions);
        m_window->menuBar()->insertMenu(before, menu);
        m_menus.append(menu);
    }
}

void WhaleWindowPlugins::tearDown()
{
    if (m_watchingMenuBar) {
        m_window->menuBar()->removeEventFilter(this);
        m_watchingMenuBar = false;
    }
    for (const QPointer<QMenu> &menu : std::as_const(m_menus)) {
        delete menu.data();
    }
    m_menus.clear();
    m_panelActions.clear();

    // A panel owns its widget (Orcinus::Panel::widget()): take it out of the dock first.
    for (PanelSlot *slot : std::as_const(m_panels)) {
        slot->dock->removeEventFilter(this);
        if (slot->panel) {
            QPointer<QWidget> widget = slot->panel->widget();
            if (widget) {
                widget->hide();
                widget->setParent(nullptr);
            }
            delete slot->panel;
            delete widget.data(); // in case the panel did not delete it
        }
        delete slot;
    }
    m_panels.clear();

    for (const ExtensionEntry &entry : std::as_const(m_extensions)) {
        delete entry.extension;
    }
    m_extensions.clear();

    delete m_context;
    m_context = nullptr;
}

QList<Orcinus::WindowExtension *> WhaleWindowPlugins::extensions() const
{
    QList<Orcinus::WindowExtension *> extensions;
    for (const ExtensionEntry &entry : m_extensions) {
        extensions.append(entry.extension);
    }
    return extensions;
}

Orcinus::WindowContext *WhaleWindowPlugins::context() const
{
    return m_context;
}

#include "moc_whalewindowplugins.cpp"
