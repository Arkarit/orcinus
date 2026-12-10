/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "orcinus/viewplugin.h"

#include <QUrl>

namespace Orcinus
{
class ViewPluginPrivate
{
};

ViewPlugin::ViewPlugin(QObject *parent)
    : QObject(parent)
{
}

ViewPlugin::~ViewPlugin() = default;

bool ViewPlugin::supportsUrl(const QUrl &url) const
{
    Q_UNUSED(url)
    return true;
}

#include "moc_viewplugin.cpp"
}
