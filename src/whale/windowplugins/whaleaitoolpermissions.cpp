/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "whaleaitoolpermissions.h"

#include <KConfigGroup>
#include <KSharedConfig>

namespace
{
KConfigGroup permissionsGroup()
{
    return KConfigGroup(KSharedConfig::openConfig(), QStringLiteral("AiToolPermissions"));
}

QString key(const QString &pluginId, const Orcinus::AiToolInfo &info)
{
    return pluginId + QLatin1Char('/') + info.id();
}
}

WhaleAiToolPermissions *WhaleAiToolPermissions::instance()
{
    static WhaleAiToolPermissions *permissions = new WhaleAiToolPermissions;
    return permissions;
}

WhaleAiToolPermissions::Permission WhaleAiToolPermissions::permission(const QString &pluginId, const Orcinus::AiToolInfo &info)
{
    return fromString(permissionsGroup().readEntry(key(pluginId, info), QString()), info.defaultPermission());
}

void WhaleAiToolPermissions::setPermission(const QString &pluginId, const Orcinus::AiToolInfo &info, Permission permission)
{
    KConfigGroup config = permissionsGroup();
    if (permission == info.defaultPermission()) {
        config.deleteEntry(key(pluginId, info));
    } else {
        config.writeEntry(key(pluginId, info), toString(permission));
    }
}

void WhaleAiToolPermissions::notify()
{
    permissionsGroup().sync();
    Q_EMIT instance()->changed();
}

QString WhaleAiToolPermissions::toString(Permission permission)
{
    switch (permission) {
    case Permission::Allowed:
        return QStringLiteral("allowed");
    case Permission::Ask:
        return QStringLiteral("ask");
    case Permission::Denied:
        return QStringLiteral("denied");
    }
    return QString();
}

WhaleAiToolPermissions::Permission WhaleAiToolPermissions::fromString(const QString &text, Permission fallback)
{
    if (text == QLatin1String("allowed")) {
        return Permission::Allowed;
    }
    if (text == QLatin1String("ask")) {
        return Permission::Ask;
    }
    if (text == QLatin1String("denied")) {
        return Permission::Denied;
    }
    return fallback;
}

#include "moc_whaleaitoolpermissions.cpp"
