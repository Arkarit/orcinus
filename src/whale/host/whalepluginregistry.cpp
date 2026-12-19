/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "whalepluginregistry.h"

#include "orcinus/windowplugin.h"
#include "whalepluginmetadata.h"
#include "whaleviewdebug.h"

#include <KPluginFactory>

#include <QCoreApplication>

WhalePluginRegistry::WhalePluginRegistry(QObject *parent)
    : QObject(parent)
{
}

WhalePluginRegistry::~WhalePluginRegistry() = default;

WhalePluginRegistry *WhalePluginRegistry::instance()
{
    static WhalePluginRegistry *registry = new WhalePluginRegistry(QCoreApplication::instance());
    return registry;
}

QList<KPluginMetaData> WhalePluginRegistry::modules()
{
    scan();
    return m_modules;
}

QList<WhalePluginRegistry::WindowPluginEntry> WhalePluginRegistry::windowPlugins()
{
    if (m_windowPluginsLoaded) {
        return m_windowPlugins;
    }
    m_windowPluginsLoaded = true;

    const QList<KPluginMetaData> metaDataList = modules();
    for (const KPluginMetaData &metaData : metaDataList) {
        const auto result = KPluginFactory::loadFactory(metaData);
        if (!result) {
            qCWarning(WhaleViewDebug).noquote() << "Could not load plugin" << metaData.pluginId() << "from" << metaData.fileName() << ":" << result.errorText;
            continue;
        }
        // A module may offer only a version control plugin; then there is nothing to create here.
        auto *plugin = result.plugin->create<Orcinus::WindowPlugin>(this);
        if (plugin) {
            m_windowPlugins.append({metaData.pluginId(), plugin});
        } else {
            qCDebug(WhaleViewDebug) << "The plugin" << metaData.pluginId() << "has no window plugin";
        }
    }
    return m_windowPlugins;
}

Orcinus::WindowPlugin *WhalePluginRegistry::windowPlugin(const QString &pluginId)
{
    const QList<WindowPluginEntry> plugins = windowPlugins();
    const auto it = std::find_if(plugins.cbegin(), plugins.cend(), [&pluginId](const WindowPluginEntry &entry) {
        return entry.pluginId == pluginId;
    });
    return it == plugins.cend() ? nullptr : it->plugin;
}

QString WhalePluginRegistry::pluginName(const QString &pluginId)
{
    const QList<KPluginMetaData> metaDataList = modules();
    for (const KPluginMetaData &metaData : metaDataList) {
        if (metaData.pluginId() == pluginId && !metaData.name().isEmpty()) {
            return metaData.name();
        }
    }
    return pluginId;
}

void WhalePluginRegistry::scan()
{
    if (m_scanned) {
        return;
    }
    m_scanned = true;

    const QList<KPluginMetaData> compatible = WhalePluginMetaData::findCompatible(WhalePluginMetaData::moduleNamespace());
    for (const KPluginMetaData &metaData : compatible) {
        if (WhalePluginMetaData::isEnabled(metaData)) {
            m_modules.append(metaData);
        } else {
            qCDebug(WhaleViewDebug) << "The plugin" << metaData.pluginId() << "is disabled";
        }
    }
}

#include "moc_whalepluginregistry.cpp"
