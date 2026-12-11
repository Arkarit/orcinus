/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "whalepluginmetadata.h"

#include "dolphindebug.h"
#include "orcinus/version.h"

#include <KSharedConfig>

#include <QJsonValue>
#include <QRegularExpression>

#include <algorithm>

namespace WhalePluginMetaData
{
QString moduleNamespace()
{
    return QStringLiteral("orcinus/plugins");
}

bool isApiVersionCompatible(const QString &pluginVersion, int hostMajor, int hostMinor, QString *reason)
{
    static const QRegularExpression format(QStringLiteral("^(\\d{1,4})\\.(\\d{1,4})$"));
    const QRegularExpressionMatch match = format.match(pluginVersion);
    const QString hostVersion = QStringLiteral("%1.%2").arg(hostMajor).arg(hostMinor);
    QString why;
    if (!match.hasMatch()) {
        why = QStringLiteral("its plugin API version \"%1\" is not of the form \"major.minor\"").arg(pluginVersion);
    } else {
        const int major = match.captured(1).toInt();
        const int minor = match.captured(2).toInt();
        const bool fits = (hostMajor == 0) ? (major == 0 && minor == hostMinor) : (major == hostMajor && minor <= hostMinor);
        if (!fits) {
            why = QStringLiteral("it was built for plugin API version %1, but this Orcinus provides version %2; rebuild the plugin against this Orcinus")
                      .arg(pluginVersion, hostVersion);
        }
    }
    if (reason) {
        *reason = why;
    }
    return why.isEmpty();
}

bool isCompatible(const KPluginMetaData &metaData, QString *reason)
{
    auto reject = [reason](const QString &text) {
        if (reason) {
            *reason = text;
        }
        return false;
    };

    if (metaData.pluginId().isEmpty()) {
        return reject(QStringLiteral("the metadata has no plugin ID"));
    }

    const QJsonValue version = metaData.rawData().value(QLatin1String(ORCINUS_PLUGIN_API_VERSION_KEY));
    if (version.isUndefined()) {
        return reject(QStringLiteral("the metadata has no \"%1\" entry").arg(QLatin1String(ORCINUS_PLUGIN_API_VERSION_KEY)));
    }
    if (!version.isString()) {
        return reject(QStringLiteral("\"%1\" is not a string \"major.minor\"").arg(QLatin1String(ORCINUS_PLUGIN_API_VERSION_KEY)));
    }
    return isApiVersionCompatible(version.toString(), ORCINUS_PLUGIN_API_VERSION_MAJOR, ORCINUS_PLUGIN_API_VERSION_MINOR, reason);
}

KConfigGroup enabledStateConfig()
{
    return KConfigGroup(KSharedConfig::openConfig(), QStringLiteral("Plugins"));
}

bool isEnabled(const KPluginMetaData &metaData)
{
    return metaData.isEnabled(enabledStateConfig());
}

QList<KPluginMetaData> findCompatible(const QString &pluginNamespace, QList<Rejected> *rejected)
{
    QList<KPluginMetaData> compatible;
    const QList<KPluginMetaData> candidates = KPluginMetaData::findPlugins(pluginNamespace);
    for (const KPluginMetaData &metaData : candidates) {
        QString reason;
        if (isCompatible(metaData, &reason)) {
            compatible.append(metaData);
        } else {
            qCWarning(DolphinDebug).noquote() << "Ignoring plugin" << metaData.fileName() << ":" << reason;
            if (rejected) {
                rejected->append({metaData, reason});
            }
        }
    }
    // A stable order for menus and lists, whatever order the plugin directories are read in.
    std::stable_sort(compatible.begin(), compatible.end(), [](const KPluginMetaData &a, const KPluginMetaData &b) {
        return a.pluginId() < b.pluginId();
    });
    return compatible;
}
}
