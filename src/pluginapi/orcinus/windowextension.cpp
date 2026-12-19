/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "orcinus/windowextension.h"

#include "orcinus/panel.h"
#include "orcinus/windowcontext.h"

#include <QAction>

namespace Orcinus
{
class WindowExtensionPrivate
{
public:
    WindowContext *context;
};

WindowExtension::WindowExtension(WindowContext *context, QObject *parent)
    : QObject(parent)
    , d(new WindowExtensionPrivate{context})
{
}

WindowExtension::~WindowExtension() = default;

QList<PanelInfo> WindowExtension::panels() const
{
    return {};
}

Panel *WindowExtension::createPanel(const QString &id)
{
    Q_UNUSED(id)
    return nullptr;
}

SettingsPage *WindowExtension::createPanelSettingsPage(const QString &, QWidget *)
{
    return nullptr;
}

QList<QAction *> WindowExtension::actions() const
{
    return {};
}

QString WindowExtension::menuTitle() const
{
    return QString();
}

WindowContext *WindowExtension::context() const
{
    return d->context;
}

}

#include "moc_windowextension.cpp"
