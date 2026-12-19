/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef WHALEPLUGINCONFIGDIALOG_H
#define WHALEPLUGINCONFIGDIALOG_H

#include <QDialog>
#include <QPair>

class QDialogButtonBox;

namespace Orcinus
{
class SettingsPage;
class WindowPlugin;
}

/**
 * @brief The settings of one plugin (Orcinus::WindowPlugin::createSettingsPage()) in a window of
 * their own, with the buttons the page does not have.
 */
class WhalePluginConfigDialog : public QDialog
{
    Q_OBJECT

public:
    /**
     * @param panels The panels of the plugin, as object names of their dock widgets and titles:
     *        the dialog has links to their settings.
     */
    WhalePluginConfigDialog(Orcinus::WindowPlugin *plugin, const QString &name, const QList<QPair<QString, QString>> &panels, QWidget *parent);
    ~WhalePluginConfigDialog() override;

Q_SIGNALS:
    /** The user followed the link to the settings of a panel; the dialog is closed then. */
    void panelSettingsRequested(const QString &dockName);

private:
    void apply();
    void setModified(bool modified);
    void leaveTo(const QString &dockName);

    Orcinus::SettingsPage *m_page;
    QDialogButtonBox *m_buttons;
    bool m_modified = false;
};

#endif
