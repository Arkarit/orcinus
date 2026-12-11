/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "orcinus/windowcontext.h"

namespace Orcinus
{
class WindowContextPrivate
{
};

WindowContext::WindowContext(QObject *parent)
    : QObject(parent)
{
}

WindowContext::~WindowContext() = default;

}

#include "moc_windowcontext.cpp"
