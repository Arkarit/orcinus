/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "orcinus/view.h"

#include "orcinus/viewcontext.h"

namespace Orcinus
{
class ViewPrivate
{
public:
    ViewContext *context;
};

View::View(ViewContext *context, QObject *parent)
    : QObject(parent)
    , d(new ViewPrivate{context})
{
}

View::~View() = default;

ViewCapabilities View::capabilities() const
{
    return {};
}

void View::activate()
{
}

void View::deactivate()
{
}

QByteArray View::saveState() const
{
    return {};
}

void View::restoreState(const QByteArray &state)
{
    Q_UNUSED(state)
}

void View::startRename(const QUrl &url)
{
    Q_UNUSED(url)
}

QList<QUrl> View::selectedItems() const
{
    return d->context->selection().selected();
}

void View::showLinkedSelection(const Selection &selection)
{
    d->context->setSelection(selection);
}

ViewContext *View::context() const
{
    return d->context;
}

#include "moc_view.cpp"
}
