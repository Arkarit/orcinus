/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "orcinus/windowplugin.h"

namespace Orcinus
{
class WindowPluginPrivate
{
};

WindowPlugin::WindowPlugin(QObject *parent)
    : QObject(parent)
{
}

WindowPlugin::~WindowPlugin() = default;

}

#include "moc_windowplugin.cpp"
