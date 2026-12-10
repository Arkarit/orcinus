/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "orcinus/viewcontext.h"

namespace Orcinus
{
class ViewContextPrivate
{
};

ViewContext::ViewContext(QObject *parent)
    : QObject(parent)
{
}

ViewContext::~ViewContext() = default;

#include "moc_viewcontext.cpp"
}
