/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "orcinus/panelinfo.h"

namespace Orcinus
{
class PanelInfoData : public QSharedData
{
public:
    QString id;
    QString title;
    QIcon icon;
    Qt::DockWidgetArea defaultArea = Qt::RightDockWidgetArea;
    QKeySequence defaultShortcut;
};

PanelInfo::PanelInfo(const QString &id, const QString &title, const QIcon &icon)
    : d(new PanelInfoData)
{
    d->id = id;
    d->title = title;
    d->icon = icon;
}

PanelInfo::PanelInfo(const PanelInfo &other) = default;
PanelInfo &PanelInfo::operator=(const PanelInfo &other) = default;
PanelInfo::~PanelInfo() = default;

QString PanelInfo::id() const
{
    return d->id;
}

QString PanelInfo::title() const
{
    return d->title;
}

QIcon PanelInfo::icon() const
{
    return d->icon;
}

Qt::DockWidgetArea PanelInfo::defaultArea() const
{
    return d->defaultArea;
}

void PanelInfo::setDefaultArea(Qt::DockWidgetArea area)
{
    d->defaultArea = area;
}

QKeySequence PanelInfo::defaultShortcut() const
{
    return d->defaultShortcut;
}

void PanelInfo::setDefaultShortcut(const QKeySequence &shortcut)
{
    d->defaultShortcut = shortcut;
}

}
