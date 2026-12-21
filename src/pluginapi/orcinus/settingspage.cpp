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
public:
    QString title;
};

SettingsPage::SettingsPage(QWidget *parent)
    : QWidget(parent)
    , d(new SettingsPagePrivate)
{
}

SettingsPage::~SettingsPage() = default;

QString SettingsPage::title() const
{
    return d->title;
}

void SettingsPage::setTitle(const QString &title)
{
    d->title = title;
}
}

#include "moc_settingspage.cpp"
