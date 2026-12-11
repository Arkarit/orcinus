/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef WHALEPLUGINMETADATA_H
#define WHALEPLUGINMETADATA_H

#include "dolphin_export.h"

#include <KConfigGroup>
#include <KPluginMetaData>

#include <QList>
#include <QString>

/**
 * @brief Checks shared by all kinds of Orcinus plugins (#35): API version and enabled state.
 *
 * Part of dolphinprivate, since the version control observer loads plugin modules as well.
 * Only metadata is read; no plugin library is loaded.
 */
namespace WhalePluginMetaData
{
/**
 * @return The namespace of plugin modules with panels, actions and version control
 *         ("orcinus/plugins").
 */
DOLPHIN_EXPORT QString moduleNamespace();

/**
 * @return True if a plugin built for the API version @p pluginVersion ("major.minor") can be
 *         loaded by a host with the API version @p hostMajor.@p hostMinor: in the preview
 *         (major 0) only the exact version, later the same major version and a minor version
 *         that is not newer.
 * @param reason Receives a human-readable explanation if not.
 */
DOLPHIN_EXPORT bool isApiVersionCompatible(const QString &pluginVersion, int hostMajor, int hostMinor, QString *reason = nullptr);

/**
 * @return True if the plugin described by @p metaData was built for this Orcinus' plugin API.
 * @param reason Receives a human-readable explanation if not.
 */
DOLPHIN_EXPORT bool isCompatible(const KPluginMetaData &metaData, QString *reason = nullptr);

/**
 * @return The configuration group with the enabled state of the plugins ("Plugins" in
 *         Orcinus' configuration, keys "<pluginId>Enabled", as written by KPluginWidget).
 */
DOLPHIN_EXPORT KConfigGroup enabledStateConfig();

/**
 * @return True if the plugin is enabled: as configured, else as its metadata's
 *         "EnabledByDefault" says.
 */
DOLPHIN_EXPORT bool isEnabled(const KPluginMetaData &metaData);

/**
 * A plugin that was found but cannot be used.
 */
struct Rejected {
    KPluginMetaData metaData;
    QString reason;
};

/**
 * @return The compatible plugins in @p pluginNamespace, sorted by plugin ID, enabled or not.
 *         Incompatible ones are logged as warnings and, if @p rejected is given, added there.
 */
DOLPHIN_EXPORT QList<KPluginMetaData> findCompatible(const QString &pluginNamespace, QList<Rejected> *rejected = nullptr);
}

#endif
