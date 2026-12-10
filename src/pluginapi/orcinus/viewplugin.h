/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#ifndef ORCINUS_VIEWPLUGIN_H
#define ORCINUS_VIEWPLUGIN_H

#include "orcinus/orcinusplugins_export.h"

#include <QObject>

#include <memory>

class QUrl;

namespace Orcinus
{
class View;
class ViewContext;
class ViewPluginPrivate;

/**
 * @brief Entry point of a native Whale view plugin.
 *
 * A plugin is a KCoreAddons plugin in the namespace "orcinus/views", declared with
 * K_PLUGIN_CLASS_WITH_JSON. Its JSON metadata must contain the integer key
 * "X-Orcinus-PluginApi" (ORCINUS_PLUGIN_API_VERSION_KEY) with the version
 * ORCINUS_PLUGIN_API_VERSION_STRING ("major.minor") the plugin was built against.
 *
 * Whale creates at most one instance of each plugin and never unloads it.
 * The instance creates one View per view area.
 */
class ORCINUSPLUGINS_EXPORT ViewPlugin : public QObject
{
    Q_OBJECT

public:
    explicit ViewPlugin(QObject *parent = nullptr);
    ~ViewPlugin() override;

    /**
     * Creates a new view for one view area.
     * @param context The host interface for the new view. It outlives the view.
     * @param parent  The owner of the new view.
     */
    virtual View *createView(ViewContext *context, QObject *parent) = 0;

    /**
     * @return True if the plugin can show the location @p url.
     *         The default implementation returns true.
     */
    virtual bool supportsUrl(const QUrl &url) const;

private:
    const std::unique_ptr<ViewPluginPrivate> d;
};
}

#endif
