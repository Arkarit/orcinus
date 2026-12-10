/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "orcinus/treescanner.h"

namespace Orcinus
{
class TreeScannerPrivate
{
};

TreeScanner::TreeScanner(QObject *parent)
    : QObject(parent)
{
}

TreeScanner::~TreeScanner() = default;

#include "moc_treescanner.cpp"
}
