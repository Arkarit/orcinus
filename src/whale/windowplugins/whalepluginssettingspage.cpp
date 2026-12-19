/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "whalepluginssettingspage.h"

#include "dolphindockwidget.h"
#include "dolphinmainwindow.h"
#include "orcinus/windowplugin.h"
#include "whalepluginconfigdialog.h"
#include "whalepluginmetadata.h"
#include "whalepluginregistry.h"
#include "whaleviewregistry.h"
#include "whalewindowplugins.h"

#include <KLocalizedString>
#include <KMessageWidget>
#include <KPluginWidget>

#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

WhalePluginsSettingsPage::WhalePluginsSettingsPage(QWidget *parent, DolphinMainWindow *window)
    : SettingsPageBase(parent)
    , m_window(window)
    , m_pluginWidget(new KPluginWidget(this))
    , m_restartMessage(new KMessageWidget(this))
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    m_restartMessage->setText(i18nc("@info", "Changes to the plugins take effect after restarting Orcinus."));
    m_restartMessage->setMessageType(KMessageWidget::Information);
    m_restartMessage->setCloseButtonVisible(false);
    m_restartMessage->setVisible(false);
    layout->addWidget(m_restartMessage);

    QList<WhalePluginMetaData::Rejected> rejected;
    const QList<KPluginMetaData> modules = WhalePluginMetaData::findCompatible(WhalePluginMetaData::moduleNamespace(), &rejected);
    const QList<KPluginMetaData> views = WhalePluginMetaData::findCompatible(WhaleViewRegistry::pluginNamespace(), &rejected);

    m_pluginWidget->setConfig(WhalePluginMetaData::enabledStateConfig());
    // Before the plugins are added: each row is created once.
    m_pluginWidget->setAdditionalButtonHandler([this](const KPluginMetaData &metaData) -> QPushButton * {
        const Orcinus::WindowPlugin *plugin = WhalePluginRegistry::instance()->windowPlugin(metaData.pluginId());
        if (!plugin || !plugin->hasSettings()) {
            return nullptr;
        }
        auto *button = new QPushButton(QIcon::fromTheme(QStringLiteral("configure")), QString());
        button->setObjectName(QStringLiteral("configure_") + metaData.pluginId());
        button->setToolTip(i18nc("@info:tooltip %1 is the name of a plugin", "Configure %1…", metaData.name()));
        button->setAccessibleName(button->toolTip());
        connect(button, &QPushButton::clicked, this, [this, pluginId = metaData.pluginId()] {
            configurePlugin(pluginId);
        });
        return button;
    });
    if (!modules.isEmpty()) {
        m_pluginWidget->addPlugins(modules, i18nc("@title:group plugins that add panels and menus", "Panels and Menus"));
    }
    if (!views.isEmpty()) {
        m_pluginWidget->addPlugins(views, i18nc("@title:group plugins that add view modes", "Views"));
    }
    layout->addWidget(m_pluginWidget, 1);

    if (!rejected.isEmpty()) {
        QStringList lines;
        for (const WhalePluginMetaData::Rejected &plugin : std::as_const(rejected)) {
            const QString name = plugin.metaData.name().isEmpty() ? plugin.metaData.fileName() : plugin.metaData.name();
            lines.append(xi18nc("@info plugin name: reason (the reason is not translated)", "<emphasis strong='true'>%1</emphasis>: %2", name, plugin.reason));
        }
        auto *rejectedLabel = new QLabel(this);
        rejectedLabel->setObjectName(QStringLiteral("rejectedPlugins"));
        rejectedLabel->setWordWrap(true);
        rejectedLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
        rejectedLabel->setText(i18nc("@info", "Not loaded:") + QStringLiteral("<br>") + lines.join(QStringLiteral("<br>")));
        layout->addWidget(rejectedLabel);
    }

    connect(m_pluginWidget, &KPluginWidget::changed, this, [this]() {
        m_restartMessage->animatedShow();
        Q_EMIT changed();
    });
}

WhalePluginsSettingsPage::~WhalePluginsSettingsPage() = default;

void WhalePluginsSettingsPage::applySettings()
{
    m_pluginWidget->save();
}

void WhalePluginsSettingsPage::restoreDefaults()
{
    m_pluginWidget->defaults();
}

void WhalePluginsSettingsPage::configurePlugin(const QString &pluginId)
{
    Orcinus::WindowPlugin *plugin = WhalePluginRegistry::instance()->windowPlugin(pluginId);
    if (!plugin || !plugin->hasSettings()) {
        return;
    }
    QList<QPair<QString, QString>> panels;
    if (m_window && m_window->whaleWindowPlugins()) {
        const QList<DolphinDockWidget *> docks = m_window->whaleWindowPlugins()->panelsOfPlugin(pluginId);
        for (const DolphinDockWidget *dock : docks) {
            panels.append({dock->objectName(), dock->windowTitle()});
        }
    }
    auto *dialog = new WhalePluginConfigDialog(plugin, WhalePluginRegistry::instance()->pluginName(pluginId), panels, this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    connect(dialog, &WhalePluginConfigDialog::panelSettingsRequested, this, &WhalePluginsSettingsPage::panelSettingsRequested);
    dialog->open();
}

QIcon WhalePluginsSettingsPage::icon()
{
    return QIcon::fromTheme(QStringLiteral("preferences-plugin"), QIcon::fromTheme(QStringLiteral("plugins")));
}

#include "moc_whalepluginssettingspage.cpp"
