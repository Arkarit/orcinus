/*
 * SPDX-FileCopyrightText: 2024 Benedikt Thiemer <numerfolt@posteo.de>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef PANELSETTINGSPAGE_H
#define PANELSETTINGSPAGE_H

#include "config-dolphin.h"
#include "settings/settingspagebase.h"

#include <QPointer>

class DolphinDockWidget;
class DolphinMainWindow;
class QCheckBox;
class QComboBox;
class QFormLayout;
class QListWidget;
class QRadioButton;
class QStackedWidget;

namespace Orcinus
{
class SettingsPage;
}

/**
 * @brief Page for the panels: a list of them, and the settings of the selected one.
 *
 * The position belongs to one window, the other settings to all of them.
 */
class PanelSettingsPage : public SettingsPageBase
{
    Q_OBJECT

public:
    /**
     * @param window The window whose panels are listed.
     */
    explicit PanelSettingsPage(DolphinMainWindow *window, QWidget *parent = nullptr);
    ~PanelSettingsPage() override;

    /** @see SettingsPageBase::applySettings() */
    void applySettings() override;

    /** @see SettingsPageBase::restoreDefaults() */
    void restoreDefaults() override;

    /** Selects the panel in the dock widget with the object name @p dockName. */
    void setCurrentPanel(const QString &dockName);

Q_SIGNALS:
    /** The user followed the link to the page "AI Support". */
    void aiSettingsRequested();
    /** The user followed the link to the settings of the plugin a panel belongs to. */
    void pluginSettingsRequested(const QString &pluginId);

private:
    struct PanelEntry {
        QPointer<DolphinDockWidget> dock;
        QComboBox *position;
        /** The position the panel has; the combo box shows another one if the user changed it. */
        int currentPosition;
    };

    void addPanel(DolphinDockWidget *dock);
    void addInformationOptions(QFormLayout *layout);
    void addFoldersOptions(QFormLayout *layout);
    void addCanvasOptions(QFormLayout *layout);
    void addPluginOptions(QFormLayout *layout, const QString &dockName);
    /** Follows a panel that was moved while the dialog is open, unless the user chose a position. */
    void updatePosition(PanelEntry &entry);
    void loadSettings();
#if HAVE_BALOO
    void showPreviewToggled();
#endif

private:
    DolphinMainWindow *const m_window;
    QListWidget *m_panelList;
    QStackedWidget *m_panelPages;
    QList<PanelEntry> m_panels;
    /** The settings the plugins have for their panels. */
    QList<Orcinus::SettingsPage *> m_pluginPages;

    QCheckBox *m_showPreview;
    QCheckBox *m_autoPlayMedia;
    QCheckBox *m_showHovered;
    QRadioButton *m_dateFormatLong;
    QRadioButton *m_dateFormatShort;
    QCheckBox *m_limitFoldersPanelToHome;
    QComboBox *m_canvasTabs;
};

#endif
