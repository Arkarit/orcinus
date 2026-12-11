/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "whaleviewregistry.h"

#include "orcinus/viewplugin.h"
#include "whalepluginmetadata.h"
#include "whaleviewdebug.h"

#include <KPluginFactory>

WhaleViewRegistry::WhaleViewRegistry(QObject *parent)
    : QObject(parent)
{
}

WhaleViewRegistry::~WhaleViewRegistry() = default;

QString WhaleViewRegistry::pluginNamespace()
{
    return QStringLiteral("orcinus/views");
}

bool WhaleViewRegistry::isCompatible(const KPluginMetaData &metaData, QString *reason)
{
    return WhalePluginMetaData::isCompatible(metaData, reason);
}

bool WhaleViewRegistry::isApiVersionCompatible(const QString &pluginVersion, int hostMajor, int hostMinor, QString *reason)
{
    return WhalePluginMetaData::isApiVersionCompatible(pluginVersion, hostMajor, hostMinor, reason);
}

QList<KPluginMetaData> WhaleViewRegistry::plugins()
{
    scan();
    if (m_unavailablePluginIds.isEmpty()) {
        return m_plugins;
    }
    QList<KPluginMetaData> available;
    for (const KPluginMetaData &metaData : std::as_const(m_plugins)) {
        if (!m_unavailablePluginIds.contains(metaData.pluginId())) {
            available.append(metaData);
        }
    }
    return available;
}

KPluginMetaData WhaleViewRegistry::pluginMetaData(const QString &pluginId)
{
    scan();
    if (m_unavailablePluginIds.contains(pluginId)) {
        return {};
    }
    for (const KPluginMetaData &metaData : std::as_const(m_plugins)) {
        if (metaData.pluginId() == pluginId) {
            return metaData;
        }
    }
    return {};
}

Orcinus::ViewPlugin *WhaleViewRegistry::plugin(const QString &pluginId)
{
    if (m_unavailablePluginIds.contains(pluginId)) {
        qCDebug(WhaleViewDebug) << "The view plugin" << pluginId << "is made unavailable";
        return nullptr;
    }
    if (Orcinus::ViewPlugin *instance = m_instances.value(pluginId)) {
        return instance;
    }
    if (m_failedPluginIds.contains(pluginId)) {
        return nullptr;
    }

    const KPluginMetaData metaData = pluginMetaData(pluginId);
    if (!metaData.isValid()) {
        qCWarning(WhaleViewDebug) << "No compatible view plugin with the ID" << pluginId;
        return nullptr;
    }

    const auto result = KPluginFactory::instantiatePlugin<Orcinus::ViewPlugin>(metaData, this);
    if (!result) {
        qCWarning(WhaleViewDebug).noquote() << "Could not load view plugin" << pluginId << "from" << metaData.fileName() << ":" << result.errorText;
        m_failedPluginIds.insert(pluginId);
        return nullptr;
    }

    m_instances.insert(pluginId, result.plugin);
    return result.plugin;
}

void WhaleViewRegistry::setPluginAvailable(const QString &pluginId, bool available)
{
    if (available) {
        m_unavailablePluginIds.remove(pluginId);
    } else {
        m_unavailablePluginIds.insert(pluginId);
    }
}

void WhaleViewRegistry::scan()
{
    if (m_scanned) {
        return;
    }
    m_scanned = true;

    // Whale (#35, D8): disabled view plugins are treated as not installed.
    const QList<KPluginMetaData> compatible = WhalePluginMetaData::findCompatible(pluginNamespace());
    for (const KPluginMetaData &metaData : compatible) {
        if (WhalePluginMetaData::isEnabled(metaData)) {
            m_plugins.append(metaData);
        } else {
            qCDebug(WhaleViewDebug) << "The view plugin" << metaData.pluginId() << "is disabled";
        }
    }
}

#include "moc_whaleviewregistry.cpp"
