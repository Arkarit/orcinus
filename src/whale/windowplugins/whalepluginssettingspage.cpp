/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "whalepluginssettingspage.h"

#include "dolphindockwidget.h"
#include "dolphinmainwindow.h"
#include "orcinus/settingspage.h"
#include "orcinus/windowplugin.h"
#include "whaleaimcpserver.h"
#include "whaleaitoolssettingspage.h"
#include "whalepluginmetadata.h"
#include "whalepluginregistry.h"
#include "whaleviewregistry.h"
#include "whalewindowplugins.h"

#include <KAboutPluginDialog>
#include <KLocalizedString>
#include <KMessageWidget>
#include <KTitleWidget>

#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QStackedWidget>
#include <QStyle>
#include <QTabWidget>
#include <QToolButton>
#include <QVBoxLayout>

namespace
{
QString enabledKey(const KPluginMetaData &metaData)
{
    return metaData.pluginId() + QLatin1String("Enabled");
}
}

WhalePluginsSettingsPage::WhalePluginsSettingsPage(QWidget *parent, DolphinMainWindow *window)
    : SettingsPageBase(parent)
    , m_window(window)
    , m_list(new QListWidget(this))
    , m_pages(new QStackedWidget(this))
    , m_restartMessage(new KMessageWidget(this))
{
    auto *layout = new QVBoxLayout(this);

    m_restartMessage->setText(i18nc("@info", "Changes to the plugins take effect after restarting Orcinus."));
    m_restartMessage->setMessageType(KMessageWidget::Information);
    m_restartMessage->setCloseButtonVisible(false);
    m_restartMessage->setVisible(false);
    layout->addWidget(m_restartMessage);

    auto *pluginsLayout = new QHBoxLayout();
    layout->addLayout(pluginsLayout, 1);
    pluginsLayout->addWidget(m_list);
    pluginsLayout->addWidget(m_pages, 1);
    m_list->setObjectName(QStringLiteral("pluginList"));
    // Long names are shortened; the right side has them in full.
    m_list->setTextElideMode(Qt::ElideRight);
    m_list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_list->setAccessibleName(i18nc("@label:listbox", "Plugins"));

    QList<WhalePluginMetaData::Rejected> rejected;
    const QList<KPluginMetaData> modules = WhalePluginMetaData::findCompatible(WhalePluginMetaData::moduleNamespace(), &rejected);
    const QList<KPluginMetaData> views = WhalePluginMetaData::findCompatible(WhaleViewRegistry::pluginNamespace(), &rejected);
    const QList<KPluginMetaData> plugins = modules + views;
    for (const KPluginMetaData &metaData : plugins) {
        addPlugin(metaData);
    }
    for (const WhalePluginMetaData::Rejected &plugin : std::as_const(rejected)) {
        addPlugin(plugin.metaData, plugin.reason);
    }
    if (m_plugins.isEmpty()) {
        auto *none = new QLabel(i18nc("@info", "No plugins are installed."), m_pages);
        none->setAlignment(Qt::AlignCenter);
        m_pages->addWidget(none);
    }
    m_list->setFixedWidth(std::min(210, m_list->sizeHintForColumn(0) + 2 * m_list->frameWidth() + style()->pixelMetric(QStyle::PM_ScrollBarExtent)));

    connect(m_list, &QListWidget::currentRowChanged, this, [this](int row) {
        m_pages->setCurrentIndex(row);
        if (isVisible()) {
            createSettings(row);
        }
    });
    connect(m_list, &QListWidget::itemChanged, this, [this](QListWidgetItem *item) {
        PluginEntry &entry = m_plugins[m_list->row(item)];
        if (entry.settings) {
            entry.settings->setEnabled(item->checkState() == Qt::Checked);
        }
        m_restartMessage->animatedShow();
        Q_EMIT changed();
    });
    m_list->setCurrentRow(0);
}

WhalePluginsSettingsPage::~WhalePluginsSettingsPage() = default;

void WhalePluginsSettingsPage::addPlugin(const KPluginMetaData &metaData, const QString &rejectedReason)
{
    const bool usable = rejectedReason.isEmpty();
    const QString name = metaData.name().isEmpty() ? metaData.pluginId() : metaData.name();
    const QIcon pluginIcon = QIcon::fromTheme(metaData.iconName(), icon());

    auto *item = new QListWidgetItem(usable ? pluginIcon : QIcon::fromTheme(QStringLiteral("dialog-warning")), name, m_list);
    item->setData(Qt::UserRole, metaData.pluginId());
    item->setToolTip(name);
    if (usable) {
        Qt::ItemFlags flags = Qt::ItemIsSelectable | Qt::ItemIsEnabled;
        if (!WhalePluginMetaData::enabledStateConfig().isEntryImmutable(enabledKey(metaData))) {
            flags |= Qt::ItemIsUserCheckable;
        }
        item->setFlags(flags);
        item->setCheckState(WhalePluginMetaData::isEnabled(metaData) ? Qt::Checked : Qt::Unchecked);
    } else {
        item->setForeground(palette().brush(QPalette::Disabled, QPalette::Text));
    }

    auto *scrollArea = new QScrollArea(m_pages);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setWidgetResizable(true);
    auto *page = new QWidget(scrollArea);
    auto *layout = new QVBoxLayout(page);

    auto *header = new QHBoxLayout();
    auto *title = new KTitleWidget(page);
    title->setText(name);
    title->setIcon(pluginIcon, KTitleWidget::ImageLeft);
    header->addWidget(title, 1);
    auto *about = new QToolButton(page);
    about->setAutoRaise(true);
    about->setIcon(QIcon::fromTheme(QStringLiteral("help-about")));
    about->setToolTip(i18nc("@info:tooltip", "About this plugin"));
    about->setAccessibleName(about->toolTip());
    connect(about, &QToolButton::clicked, this, [this, metaData] {
        auto *dialog = new KAboutPluginDialog(metaData, this);
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        dialog->open();
    });
    header->addWidget(about, 0, Qt::AlignTop);
    layout->addLayout(header);
    auto *description = new QLabel(metaData.description(), page);
    description->setTextFormat(Qt::PlainText);
    description->setWordWrap(true);
    layout->addWidget(description);
    layout->addSpacing(style()->pixelMetric(QStyle::PM_LayoutVerticalSpacing) + 6);

    if (!usable) {
        auto *reason = new QLabel(page);
        reason->setObjectName(QStringLiteral("rejectedReason"));
        reason->setWordWrap(true);
        reason->setTextInteractionFlags(Qt::TextSelectableByMouse);
        reason->setTextFormat(Qt::PlainText);
        reason->setText(i18nc("@info %1 is the reason, not translated", "Not loaded: %1", rejectedReason));
        layout->addWidget(reason);
    }
    auto *settingsLayout = new QVBoxLayout();
    layout->addLayout(settingsLayout);
    layout->addStretch();
    scrollArea->setWidget(page);
    m_pages->addWidget(scrollArea);

    PluginEntry entry{metaData, item};
    entry.layout = settingsLayout;
    entry.settingsCreated = !usable; // there are none
    m_plugins.append(entry);
}

void WhalePluginsSettingsPage::createSettings(int row)
{
    if (row < 0 || row >= m_plugins.count() || m_plugins.at(row).settingsCreated) {
        return;
    }
    PluginEntry &entry = m_plugins[row];
    entry.settingsCreated = true;
    QWidget *parent = entry.layout->parentWidget();
    const QString pluginId = entry.metaData.pluginId();

    // Links to the settings of its panels: they belong to the whole plugin, so above the tabs.
    if (m_window && m_window->whaleWindowPlugins()) {
        const QList<DolphinDockWidget *> docks = m_window->whaleWindowPlugins()->panelsOfPlugin(pluginId);
        for (const DolphinDockWidget *dock : docks) {
            // KAcceleratorManager adds shortcuts to the titles of the panels.
            const QString panelTitle = KLocalizedString::removeAcceleratorMarker(dock->windowTitle()).toHtmlEscaped();
            auto *link = new QLabel(QStringLiteral("<a href=\"panel\">%1</a>")
                                        .arg(i18nc("@action link to a settings page, %1 is the title of a panel", "Settings of the panel “%1”…", panelTitle)),
                                    parent);
            link->setObjectName(QStringLiteral("panelLink"));
            link->setTextInteractionFlags(Qt::TextBrowserInteraction);
            connect(link, &QLabel::linkActivated, this, [this, dockName = dock->objectName()] {
                Q_EMIT panelSettingsRequested(dockName);
            });
            entry.layout->addWidget(link);
        }
    }

    Orcinus::WindowPlugin *plugin = WhalePluginRegistry::instance()->windowPlugin(pluginId);
    QList<QWidget *> tabs;
    QStringList titles;
    if (plugin && plugin->hasSettings()) {
        const QList<Orcinus::SettingsPage *> pages = plugin->createSettingsPages(parent);
        for (Orcinus::SettingsPage *page : pages) {
            if (!page) {
                continue;
            }
            entry.pages.append(page);
            tabs.append(page);
            titles.append(page->title().isEmpty() ? i18nc("@title:tab", "Settings") : page->title());
            connect(page, &Orcinus::SettingsPage::changed, this, [this, row] {
                m_plugins[row].settingsModified = true;
                Q_EMIT changed();
            });
        }
    }
    // The tools for the AI agent (#35, P4c); known from the extensions of this window.
    if (m_window && m_window->whaleWindowPlugins()) {
        QList<Orcinus::AiToolInfo> tools;
        const QList<WhaleAiPluginTool> all = m_window->whaleWindowPlugins()->aiTools();
        for (const WhaleAiPluginTool &tool : all) {
            if (tool.pluginId == pluginId) {
                tools.append(tool.info);
            }
        }
        if (!tools.isEmpty()) {
            entry.aiTools = new WhaleAiToolsSettingsPage(pluginId, tools, parent);
            tabs.append(entry.aiTools);
            titles.append(i18nc("@title:tab", "AI Tools"));
            connect(entry.aiTools, &WhaleAiToolsSettingsPage::changed, this, [this, row] {
                m_plugins[row].settingsModified = true;
                Q_EMIT changed();
            });
        }
    }
    if (tabs.isEmpty()) {
        return;
    }
    if (tabs.size() == 1) {
        entry.settings = tabs.constFirst();
    } else {
        auto *tabWidget = new QTabWidget(parent);
        tabWidget->setObjectName(QStringLiteral("pluginTabs"));
        tabWidget->setDocumentMode(false);
        for (int i = 0; i < tabs.size(); ++i) {
            tabWidget->addTab(tabs.at(i), titles.at(i));
        }
        entry.settings = tabWidget;
    }
    entry.settings->setEnabled(entry.item->checkState() == Qt::Checked);
    entry.layout->addWidget(entry.settings);
}

void WhalePluginsSettingsPage::showEvent(QShowEvent *event)
{
    createSettings(m_list->currentRow());
    SettingsPageBase::showEvent(event);
}

void WhalePluginsSettingsPage::applySettings()
{
    KConfigGroup config = WhalePluginMetaData::enabledStateConfig();
    for (PluginEntry &entry : m_plugins) {
        if (entry.item->flags().testFlag(Qt::ItemIsUserCheckable) && entry.item->data(Qt::CheckStateRole).isValid()) {
            const bool enabled = entry.item->checkState() == Qt::Checked;
            if (enabled == entry.metaData.isEnabledByDefault()) {
                config.deleteEntry(enabledKey(entry.metaData));
            } else {
                config.writeEntry(enabledKey(entry.metaData), enabled);
            }
        }
        if (entry.settingsModified) {
            for (Orcinus::SettingsPage *page : std::as_const(entry.pages)) {
                page->apply();
            }
            if (entry.aiTools) {
                entry.aiTools->apply();
            }
            entry.settingsModified = false;
        }
    }
    config.sync();
}

void WhalePluginsSettingsPage::restoreDefaults()
{
    for (int row = 0; row < m_plugins.count(); ++row) {
        const PluginEntry &entry = m_plugins.at(row);
        if (entry.item->flags().testFlag(Qt::ItemIsUserCheckable) && entry.item->data(Qt::CheckStateRole).isValid()) {
            entry.item->setCheckState(entry.metaData.isEnabledByDefault() ? Qt::Checked : Qt::Unchecked);
        }
        createSettings(row); // also those the user has not looked at
        for (Orcinus::SettingsPage *page : std::as_const(m_plugins.at(row).pages)) {
            page->restoreDefaults();
        }
        if (m_plugins.at(row).aiTools) {
            m_plugins.at(row).aiTools->restoreDefaults();
        }
    }
}

void WhalePluginsSettingsPage::setCurrentPlugin(const QString &pluginId)
{
    for (int row = 0; row < m_plugins.count(); ++row) {
        if (m_plugins.at(row).metaData.pluginId() == pluginId) {
            m_list->setCurrentRow(row);
            return;
        }
    }
}

QIcon WhalePluginsSettingsPage::icon()
{
    return QIcon::fromTheme(QStringLiteral("preferences-plugin"), QIcon::fromTheme(QStringLiteral("plugins")));
}

#include "moc_whalepluginssettingspage.cpp"
