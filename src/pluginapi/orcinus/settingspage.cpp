/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "orcinus/settingspage.h"

namespace Orcinus
{
class SettingsPagePrivate
{
};

SettingsPage::SettingsPage(QWidget *parent)
    : QWidget(parent)
{
}

SettingsPage::~SettingsPage() = default;

}

#include "moc_settingspage.cpp"
