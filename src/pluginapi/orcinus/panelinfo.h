/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#ifndef ORCINUS_PANELINFO_H
#define ORCINUS_PANELINFO_H

#include "orcinus/orcinusplugins_export.h"

#include <QIcon>
#include <QKeySequence>
#include <QSharedDataPointer>
#include <QString>

namespace Orcinus
{
class PanelInfoData;

/**
 * @brief Describes a panel of a WindowExtension before it is created.
 */
class ORCINUSPLUGINS_EXPORT PanelInfo
{
public:
    /**
     * @param id Unique within the extension; part of the names under which Orcinus stores the
     *        panel's place and its shortcut ("plugin_<pluginId>_<id>"), so keep it stable.
     * @param title The title of the panel and of its entry in the Panels menu.
     */
    PanelInfo(const QString &id, const QString &title, const QIcon &icon = QIcon());
    PanelInfo(const PanelInfo &other);
    PanelInfo &operator=(const PanelInfo &other);
    ~PanelInfo();

    QString id() const;
    QString title() const;
    QIcon icon() const;

    /**
     * The side of the window where the panel appears the first time. Default: Qt::RightDockWidgetArea.
     */
    Qt::DockWidgetArea defaultArea() const;
    void setDefaultArea(Qt::DockWidgetArea area);

    /**
     * The default shortcut that shows and hides the panel; the user can change it.
     * Default: none.
     */
    QKeySequence defaultShortcut() const;
    void setDefaultShortcut(const QKeySequence &shortcut);

private:
    QSharedDataPointer<PanelInfoData> d;
};

}

#endif
