/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "whalepluginconfigdialog.h"

#include "orcinus/settingspage.h"
#include "orcinus/windowplugin.h"

#include <KLocalizedString>
#include <KMessageBox>

#include <QDialogButtonBox>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

WhalePluginConfigDialog::WhalePluginConfigDialog(Orcinus::WindowPlugin *plugin,
                                                 const QString &name,
                                                 const QList<QPair<QString, QString>> &panels,
                                                 QWidget *parent)
    : QDialog(parent)
    , m_page(plugin->createSettingsPage(this))
    , m_buttons(new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Apply | QDialogButtonBox::Cancel | QDialogButtonBox::RestoreDefaults, this))
{
    setWindowTitle(i18nc("@title:window %1 is the name of a plugin", "Configure %1", name));
    auto *layout = new QVBoxLayout(this);
    if (m_page) {
        layout->addWidget(m_page, 1);
        connect(m_page, &Orcinus::SettingsPage::changed, this, [this] {
            setModified(true);
        });
    }
    for (const auto &[dockName, title] : panels) {
        auto *link =
            new QLabel(QStringLiteral("<a href=\"panel\">%1</a>")
                           .arg(i18nc("@action link to a settings page, %1 is the title of a panel", "Settings of the panel “%1”…", title.toHtmlEscaped())),
                       this);
        link->setObjectName(QStringLiteral("panelLink"));
        link->setTextInteractionFlags(Qt::TextBrowserInteraction);
        connect(link, &QLabel::linkActivated, this, [this, dockName = dockName] {
            leaveTo(dockName);
        });
        layout->addWidget(link);
    }
    layout->addWidget(m_buttons);

    m_buttons->button(QDialogButtonBox::Ok)->setDefault(true);
    connect(m_buttons, &QDialogButtonBox::accepted, this, [this] {
        apply();
        accept();
    });
    connect(m_buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(m_buttons->button(QDialogButtonBox::Apply), &QPushButton::clicked, this, &WhalePluginConfigDialog::apply);
    connect(m_buttons->button(QDialogButtonBox::RestoreDefaults), &QPushButton::clicked, this, [this] {
        if (m_page) {
            m_page->restoreDefaults();
            setModified(true);
        }
    });
    setModified(false);
}

WhalePluginConfigDialog::~WhalePluginConfigDialog() = default;

void WhalePluginConfigDialog::apply()
{
    if (m_page && m_modified) {
        m_page->apply();
    }
    setModified(false);
}

void WhalePluginConfigDialog::setModified(bool modified)
{
    m_modified = modified;
    m_buttons->button(QDialogButtonBox::Apply)->setEnabled(modified);
}

void WhalePluginConfigDialog::leaveTo(const QString &dockName)
{
    if (m_modified) {
        const auto answer = KMessageBox::warningTwoActionsCancel(this,
                                                                 i18nc("@info", "You have unsaved changes. Do you want to apply the changes or discard them?"),
                                                                 i18nc("@title:window", "Unsaved Changes"),
                                                                 KStandardGuiItem::apply(),
                                                                 KStandardGuiItem::discard(),
                                                                 KStandardGuiItem::cancel());
        if (answer == KMessageBox::Cancel) {
            return;
        }
        if (answer == KMessageBox::PrimaryAction) {
            apply();
        }
    }
    accept();
    Q_EMIT panelSettingsRequested(dockName);
}

#include "moc_whalepluginconfigdialog.cpp"
