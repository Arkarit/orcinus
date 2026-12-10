/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "orcinus/previewprovider.h"

namespace Orcinus
{
class PreviewProviderPrivate
{
};

PreviewProvider::PreviewProvider(QObject *parent)
    : QObject(parent)
{
}

PreviewProvider::~PreviewProvider() = default;

#include "moc_previewprovider.cpp"
}
