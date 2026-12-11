/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "orcinus/panel.h"

namespace Orcinus
{
class PanelPrivate
{
};

Panel::Panel(QObject *parent)
    : QObject(parent)
{
}

Panel::~Panel() = default;

void Panel::activate()
{
}

void Panel::deactivate()
{
}

}

#include "moc_panel.cpp"
