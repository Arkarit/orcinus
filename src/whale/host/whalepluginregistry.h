/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef WHALEPLUGINREGISTRY_H
#define WHALEPLUGINREGISTRY_H

#include <KPluginMetaData>

#include <QList>
#include <QObject>

namespace Orcinus
{
class WindowPlugin;
}

/**
 * @brief The plugin modules in "orcinus/plugins" (#35, P3): window plugins.
 *
 * The namespace is searched once, on the first call; only compatible and enabled modules are
 * used (WhalePluginMetaData). Enabling or disabling a plugin therefore takes effect after a
 * restart. The version control plugins of the same modules are loaded by the
 * VersionControlObserver.
 */
class WhalePluginRegistry : public QObject
{
    Q_OBJECT

public:
    struct WindowPluginEntry {
        QString pluginId;
        Orcinus::WindowPlugin *plugin;
    };

    explicit WhalePluginRegistry(QObject *parent = nullptr);
    ~WhalePluginRegistry() override;

    /**
     * @return The registry of the application.
     */
    static WhalePluginRegistry *instance();

    /**
     * @return The metadata of the compatible and enabled modules, sorted by plugin ID.
     */
    QList<KPluginMetaData> modules();

    /**
     * @return The window plugins of the modules, loaded on the first call. A module without
     *         one is skipped. The registry owns the plugins.
     */
    QList<WindowPluginEntry> windowPlugins();

    /**
     * @return The window plugin of the module @p pluginId, or nullptr.
     */
    Orcinus::WindowPlugin *windowPlugin(const QString &pluginId);

    /**
     * @return The name of the module @p pluginId for the user.
     */
    QString pluginName(const QString &pluginId);

private:
    void scan();

    bool m_scanned = false;
    bool m_windowPluginsLoaded = false;
    QList<KPluginMetaData> m_modules;
    QList<WindowPluginEntry> m_windowPlugins;
};

#endif
