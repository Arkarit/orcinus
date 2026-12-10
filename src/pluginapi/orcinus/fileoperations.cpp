/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "orcinus/fileoperations.h"

namespace Orcinus
{
class FileOperationsPrivate
{
};

FileOperations::FileOperations(QObject *parent)
    : QObject(parent)
{
}

FileOperations::~FileOperations() = default;

#include "moc_fileoperations.cpp"
}
