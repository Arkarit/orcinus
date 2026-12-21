/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef WHALEAITOOLPERMISSIONS_H
#define WHALEAITOOLPERMISSIONS_H

#include "orcinus/aitool.h"

#include <QObject>

/**
 * @brief The user's permissions for the AI tools of plugins (#35, P4c).
 *
 * Stored in the group "AiToolPermissions" of the application's configuration, as
 * "<pluginId>/<toolId>" = "allowed", "ask" or "denied"; a tool without an entry has the default
 * of its AiToolInfo. All windows hear about changes through changed().
 */
class WhaleAiToolPermissions : public QObject
{
    Q_OBJECT

public:
    using Permission = Orcinus::AiToolInfo::Permission;

    /** The object whose changed() is emitted for every change. */
    static WhaleAiToolPermissions *instance();

    /** @return The user's permission for @p info of @p pluginId, or its default. */
    static Permission permission(const QString &pluginId, const Orcinus::AiToolInfo &info);

    /**
     * Stores @p permission for @p info of @p pluginId (removes the entry if it is the default).
     * Call notify() after the last change.
     */
    static void setPermission(const QString &pluginId, const Orcinus::AiToolInfo &info, Permission permission);

    /** Saves the configuration and emits changed(). */
    static void notify();

    static QString toString(Permission permission);
    static Permission fromString(const QString &text, Permission fallback);

Q_SIGNALS:
    void changed();

private:
    WhaleAiToolPermissions() = default;
};

#endif
