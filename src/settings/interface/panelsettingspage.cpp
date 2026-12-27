/*
 * SPDX-FileCopyrightText: 2024 Benedikt Thiemer <numerfolt@posteo.de>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "panelsettingspage.h"
#include "dolphin_folderspanelsettings.h"
#if HAVE_BALOO
#include "dolphin_informationpanelsettings.h"
#endif
#if HAVE_AI_CANVAS
#include "whaleaicanvassettings.h"
#endif
#include "dolphindockwidget.h"
#include "dolphinmainwindow.h"
#include "orcinus/settingspage.h"
#include "orcinus/windowplugin.h"
#include "whalepluginregistry.h"
#include "whalewindowplugins.h"

#include <KActionCollection>
#include <KActionMenu>
#include <KFormat>
#include <KLocalizedString>

#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QRadioButton>
#include <QSignalBlocker>
#include <QStackedWidget>
#include <QStyle>

namespace
{
// The position "Detached"; the others are the values of Qt::DockWidgetArea.
constexpr int Detached = Qt::NoDockWidgetArea;

int positionOf(const DolphinDockWidget *dock)
{
    const auto *window = qobject_cast<const QMainWindow *>(dock->parentWidget());
    return dock->isFloating() || !window ? Detached : window->dockWidgetArea(const_cast<DolphinDockWidget *>(dock));
}
}

PanelSettingsPage::PanelSettingsPage(DolphinMainWindow *window, QWidget *parent)
    : SettingsPageBase(parent)
    , m_window(window)
    , m_panelList(new QListWidget(this))
    , m_panelPages(new QStackedWidget(this))
    , m_showPreview(nullptr)
    , m_autoPlayMedia(nullptr)
    , m_showHovered(nullptr)
    , m_dateFormatLong(nullptr)
    , m_dateFormatShort(nullptr)
    , m_limitFoldersPanelToHome(nullptr)
    , m_canvasTabs(nullptr)
{
    auto *layout = new QVBoxLayout(this);
    auto *panelsLayout = new QHBoxLayout();
    layout->addLayout(panelsLayout, 1);
    panelsLayout->addWidget(m_panelList);
    panelsLayout->addWidget(m_panelPages, 1);
    m_panelList->setObjectName(QStringLiteral("panelList"));
    m_panelList->setAccessibleName(i18nc("@label:listbox", "Panels"));
    connect(m_panelList, &QListWidget::currentRowChanged, m_panelPages, &QStackedWidget::setCurrentIndex);

    if (window) {
        // In the order of the menu "Show Panels", with the panels of the plugins.
        const auto *panelsMenu = qobject_cast<KActionMenu *>(window->actionCollection()->action(QStringLiteral("panels")));
        const QList<QAction *> actions = panelsMenu ? panelsMenu->menu()->actions() : QList<QAction *>();
        const auto docks = window->findChildren<DolphinDockWidget *>(Qt::FindDirectChildrenOnly);
        for (const QAction *action : actions) {
            for (DolphinDockWidget *dock : docks) {
                if (dock->toggleViewAction() == action) {
                    addPanel(dock);
                }
            }
        }
    }
    m_panelList->setFixedWidth(m_panelList->sizeHintForColumn(0) + 2 * m_panelList->frameWidth() + style()->pixelMetric(QStyle::PM_ScrollBarExtent));
    m_panelList->setCurrentRow(0);

    auto *contextMenuHint =
        new QLabel(i18nc("@info", "Panel settings are also available through their context menu. Open it by pressing the right mouse button on a panel."),
                   this);
    contextMenuHint->setWordWrap(true);
    layout->addWidget(contextMenuHint);

    loadSettings();

    if (m_showPreview) {
        connect(m_showPreview, &QCheckBox::toggled, this, &PanelSettingsPage::changed);
#if HAVE_BALOO
        connect(m_showPreview, &QCheckBox::toggled, this, &PanelSettingsPage::showPreviewToggled);
#endif
        connect(m_autoPlayMedia, &QCheckBox::toggled, this, &PanelSettingsPage::changed);
        connect(m_showHovered, &QCheckBox::toggled, this, &PanelSettingsPage::changed);
        connect(m_dateFormatLong, &QRadioButton::toggled, this, &PanelSettingsPage::changed);
        connect(m_dateFormatShort, &QRadioButton::toggled, this, &PanelSettingsPage::changed);
    }
    if (m_limitFoldersPanelToHome) {
        connect(m_limitFoldersPanelToHome, &QCheckBox::toggled, this, &PanelSettingsPage::changed);
    }
    if (m_canvasTabs) {
        connect(m_canvasTabs, &QComboBox::currentIndexChanged, this, &PanelSettingsPage::changed);
    }
}

void PanelSettingsPage::addPanel(DolphinDockWidget *dock)
{
    // KAcceleratorManager adds shortcuts to the titles of the panels.
    const QString title = KLocalizedString::removeAcceleratorMarker(dock->windowTitle());
    auto *item = new QListWidgetItem(dock->toggleViewAction()->icon(), title, m_panelList);
    item->setData(Qt::UserRole, dock->objectName());

    auto *page = new QWidget(m_panelPages);
    auto *layout = new QFormLayout(page);
    m_panelPages->addWidget(page);

    auto *position = new QComboBox(page);
    position->setObjectName(dock->objectName() + QLatin1String("_position"));
    if (dock->isAreaAllowed(Qt::LeftDockWidgetArea)) {
        position->addItem(i18nc("@option:radio position of a panel", "Left"), int(Qt::LeftDockWidgetArea));
    }
    if (dock->isAreaAllowed(Qt::RightDockWidgetArea)) {
        position->addItem(i18nc("@option:radio position of a panel", "Right"), int(Qt::RightDockWidgetArea));
    }
    if (dock->isAreaAllowed(Qt::BottomDockWidgetArea)) {
        position->addItem(i18nc("@option:radio position of a panel", "Bottom"), int(Qt::BottomDockWidgetArea));
    }
    position->addItem(i18nc("@option:radio position of a panel: a window of its own", "Detached"), Detached);
    layout->addRow(i18nc("@label:listbox where a panel is in the window", "Position:"), position);

    const int current = positionOf(dock);
    position->setCurrentIndex(position->findData(current));
    m_panels.append({dock, position, current});
    connect(position, &QComboBox::currentIndexChanged, this, &PanelSettingsPage::changed);
    const auto update = [this, index = m_panels.count() - 1] {
        updatePosition(m_panels[index]);
    };
    // Later, because QDockWidget is in the middle of the change.
    connect(dock, &QDockWidget::dockLocationChanged, this, update, Qt::QueuedConnection);
    connect(dock, &QDockWidget::topLevelChanged, this, update, Qt::QueuedConnection);

    if (dock->objectName() == QLatin1String("infoDock")) {
        addInformationOptions(layout);
    } else if (dock->objectName() == QLatin1String("foldersDock")) {
        addFoldersOptions(layout);
    } else if (dock->objectName() == QLatin1String("aiCanvasDock")) {
        addCanvasOptions(layout);
    } else if (dock->objectName() == QLatin1String("aiDock")) {
        auto *link = new QLabel(QStringLiteral("<a href=\"ai\">%1</a>").arg(i18nc("@action link to a settings page", "Agents and models…")), page);
        link->setTextInteractionFlags(Qt::TextBrowserInteraction);
        connect(link, &QLabel::linkActivated, this, &PanelSettingsPage::aiSettingsRequested);
        layout->addRow(QString(), link);
    } else {
        addPluginOptions(layout, dock->objectName());
    }
}

void PanelSettingsPage::addPluginOptions(QFormLayout *layout, const QString &dockName)
{
    const WhaleWindowPlugins *plugins = m_window->whaleWindowPlugins();
    const QString pluginId = plugins ? plugins->pluginOfPanel(dockName) : QString();
    if (pluginId.isEmpty()) {
        return;
    }
    if (Orcinus::SettingsPage *page = plugins->createPanelSettingsPage(dockName, this)) {
        layout->addRow(page);
        m_pluginPages.append(page);
        connect(page, &Orcinus::SettingsPage::changed, this, &PanelSettingsPage::changed);
    }
    const Orcinus::WindowPlugin *plugin = WhalePluginRegistry::instance()->windowPlugin(pluginId);
    if (plugin && plugin->hasSettings()) {
        const QString name = WhalePluginRegistry::instance()->pluginName(pluginId);
        auto *link =
            new QLabel(QStringLiteral("<a href=\"plugin\">%1</a>")
                           .arg(i18nc("@action link to a settings page, %1 is the name of a plugin", "Settings of the plugin “%1”…", name.toHtmlEscaped())),
                       this);
        link->setObjectName(QStringLiteral("pluginLink"));
        link->setTextInteractionFlags(Qt::TextBrowserInteraction);
        connect(link, &QLabel::linkActivated, this, [this, pluginId] {
            Q_EMIT pluginSettingsRequested(pluginId);
        });
        layout->addRow(link);
    }
}

void PanelSettingsPage::addInformationOptions(QFormLayout *layout)
{
#if HAVE_BALOO
    KFormat formatter;
    QString m_longDateTime = formatter.formatRelativeDateTime(QDateTime(QDate(2024, 02, 28), QTime(10, 0)), QLocale::LongFormat);
    QString m_shortDateTime = formatter.formatRelativeDateTime(QDateTime(QDate(2024, 02, 28), QTime(10, 0)), QLocale::ShortFormat);

    m_showPreview = new QCheckBox(i18nc("@option:check", "Show previews"), this);
    m_autoPlayMedia = new QCheckBox(i18nc("@option:check", "Auto-play media files"), this);
    m_showHovered = new QCheckBox(i18nc("@option:check", "Show item on hover"), this);
    m_dateFormatLong = new QRadioButton(i18nc("@option:radio date format", "&Long, for example '%1'", m_longDateTime), this);
    m_dateFormatShort = new QRadioButton(i18nc("@option:radio date format", "&Condensed, for example '%1'", m_shortDateTime), this);

    QButtonGroup *dateFormatGroup = new QButtonGroup(this);
    dateFormatGroup->addButton(m_dateFormatLong);
    dateFormatGroup->addButton(m_dateFormatShort);

    layout->addRow(i18nc("@title:group", "Contents:"), m_showPreview);
    layout->addRow(QString(), m_autoPlayMedia);
    layout->addRow(QString(), m_showHovered);
    layout->addRow(i18nc("@title:group", "Dates:"), m_dateFormatLong);
    layout->addRow(QString(), m_dateFormatShort);
#else
    Q_UNUSED(layout)
#endif
}

void PanelSettingsPage::addFoldersOptions(QFormLayout *layout)
{
    m_limitFoldersPanelToHome = new QCheckBox(i18nc("@option:check", "Limit to home directory when inside it"), this);
    m_limitFoldersPanelToHome->setToolTip(i18nc("@info:tooltip", "Start the folder tree of the Folders panel at your home folder while you are inside it."));
    m_limitFoldersPanelToHome->setWhatsThis(xi18nc("@info:whatsthis",
                                                   "<para>When this is enabled and the current folder is in your home folder, the Folders panel "
                                                   "shows only your home folder and the folders inside it. The root folder and the other drives "
                                                   "are not shown in the panel then.</para>"
                                                   "<para>Outside your home folder, the panel shows all folders, starting from the root "
                                                   "folder.</para>"));
    layout->addRow(i18nc("@title:group", "Contents:"), m_limitFoldersPanelToHome);
}

void PanelSettingsPage::addCanvasOptions(QFormLayout *layout)
{
#if HAVE_AI_CANVAS
    using Side = WhaleAiCanvasSettings::EnumTabPosition;
    m_canvasTabs = new QComboBox(this);
    m_canvasTabs->setObjectName(QStringLiteral("canvasTabs"));
    m_canvasTabs->addItem(i18nc("@item:inlistbox side of the tabs", "Left"), int(Side::Left));
    m_canvasTabs->addItem(i18nc("@item:inlistbox side of the tabs", "Top"), int(Side::Top));
    m_canvasTabs->addItem(i18nc("@item:inlistbox side of the tabs", "Right"), int(Side::Right));
    m_canvasTabs->addItem(i18nc("@item:inlistbox side of the tabs", "Bottom"), int(Side::Bottom));
    layout->addRow(i18nc("@label:listbox side of the tabs", "Tabs:"), m_canvasTabs);
#else
    Q_UNUSED(layout)
#endif
}

void PanelSettingsPage::setCurrentPanel(const QString &dockName)
{
    for (int row = 0; row < m_panelList->count(); ++row) {
        if (m_panelList->item(row)->data(Qt::UserRole).toString() == dockName) {
            m_panelList->setCurrentRow(row);
            return;
        }
    }
}

void PanelSettingsPage::updatePosition(PanelEntry &entry)
{
    if (!entry.dock) {
        return;
    }
    const bool chosen = entry.position->currentData().toInt() != entry.currentPosition;
    entry.currentPosition = positionOf(entry.dock);
    if (!chosen) {
        const QSignalBlocker blocker(entry.position);
        entry.position->setCurrentIndex(entry.position->findData(entry.currentPosition));
    }
}

PanelSettingsPage::~PanelSettingsPage()
{
}

void PanelSettingsPage::applySettings()
{
    for (PanelEntry &entry : m_panels) {
        const int position = entry.position->currentData().toInt();
        if (!entry.dock || position == entry.currentPosition) {
            continue;
        }
        if (position == Detached) {
            entry.dock->detach();
        } else {
            entry.dock->dockAt(Qt::DockWidgetArea(position));
        }
        entry.currentPosition = position;
    }
    for (Orcinus::SettingsPage *page : std::as_const(m_pluginPages)) {
        page->apply();
    }

#if HAVE_BALOO
    if (m_showPreview) {
        InformationPanelSettings *settings = InformationPanelSettings::self();
        settings->setPreviewsShown(m_showPreview->isChecked());
        settings->setPreviewsAutoPlay(m_autoPlayMedia->isChecked());
        settings->setShowHovered(m_showHovered->isChecked());
        settings->setDateFormat(m_dateFormatShort->isChecked());
        settings->save();
    }
#endif

    if (m_limitFoldersPanelToHome) {
        FoldersPanelSettings *foldersPanelSettings = FoldersPanelSettings::self();
        foldersPanelSettings->setLimitFoldersPanelToHome(m_limitFoldersPanelToHome->isChecked());
        foldersPanelSettings->save();
    }

#if HAVE_AI_CANVAS
    if (m_canvasTabs) {
        WhaleAiCanvasSettings::setTabPosition(m_canvasTabs->currentData().toInt());
        WhaleAiCanvasSettings::self()->save();
    }
#endif
}

void PanelSettingsPage::restoreDefaults()
{
    for (const PanelEntry &entry : std::as_const(m_panels)) {
        const int index = entry.dock ? entry.position->findData(int(entry.dock->defaultArea())) : -1;
        if (index >= 0 && entry.dock->defaultArea() != Qt::NoDockWidgetArea) {
            entry.position->setCurrentIndex(index);
        }
    }
    for (Orcinus::SettingsPage *page : std::as_const(m_pluginPages)) {
        page->restoreDefaults();
    }

#if HAVE_BALOO
    InformationPanelSettings *settings = InformationPanelSettings::self();
    settings->useDefaults(true);
#endif
    FoldersPanelSettings *foldersPanelSettings = FoldersPanelSettings::self();
    foldersPanelSettings->useDefaults(true);
#if HAVE_AI_CANVAS
    WhaleAiCanvasSettings::self()->useDefaults(true);
#endif
    loadSettings();
#if HAVE_AI_CANVAS
    WhaleAiCanvasSettings::self()->useDefaults(false);
#endif
    foldersPanelSettings->useDefaults(false);
#if HAVE_BALOO
    settings->useDefaults(false);
#endif
}

void PanelSettingsPage::loadSettings()
{
#if HAVE_BALOO
    if (m_showPreview) {
        m_showPreview->setChecked(InformationPanelSettings::previewsShown());
        m_autoPlayMedia->setChecked(InformationPanelSettings::previewsAutoPlay());
        m_autoPlayMedia->setEnabled(InformationPanelSettings::previewsShown());
        m_showHovered->setChecked(InformationPanelSettings::showHovered());
        m_dateFormatLong->setChecked(!InformationPanelSettings::dateFormat());
        m_dateFormatShort->setChecked(InformationPanelSettings::dateFormat());
    }
#endif
    if (m_limitFoldersPanelToHome) {
        m_limitFoldersPanelToHome->setChecked(FoldersPanelSettings::limitFoldersPanelToHome());
    }
#if HAVE_AI_CANVAS
    if (m_canvasTabs) {
        m_canvasTabs->setCurrentIndex(m_canvasTabs->findData(WhaleAiCanvasSettings::tabPosition()));
    }
#endif
}

#if HAVE_BALOO
void PanelSettingsPage::showPreviewToggled()
{
    const bool checked = m_showPreview->isChecked();
    m_autoPlayMedia->setEnabled(checked);
}
#endif

#include "moc_panelsettingspage.cpp"
