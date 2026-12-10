/*
 * SPDX-FileCopyrightText: 2006 Peter Penz (peter.penz@gmx.at) and Patrice Tremblay
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "generalviewsettingspage.h"
#include "dolphin_generalsettings.h"
#include "dolphindebug.h"
#include "dolphinmainwindow.h"
#include "views/copynametemplate.h"
#include "views/viewproperties.h"

#include <KActionCollection>
#include <KLocalizedString>

#include <QApplication>
#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QFontDatabase>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMimeDatabase>
#include <QVBoxLayout>

GeneralViewSettingsPage::GeneralViewSettingsPage(const QUrl &url, QWidget *parent)
    : SettingsPageBase(parent)
    , m_url(url)
{
    QFormLayout *topLayout = new QFormLayout(this);
    topLayout->setFormAlignment(Qt::AlignHCenter);

    // Display style
    m_globalViewProps = new QRadioButton(i18nc("@option:radio", "Use common display style for all folders"));
    // i18n: The information in this sentence contradicts the preceding sentence. That's what the word "still" is communicating.
    // The previous sentence is "Use common display style for all folders".
    QLabel *globalViewPropsLabel = new QLabel(i18nc("@info", "Some special views like search, recent files, or trash will still use a custom display style."));
    globalViewPropsLabel->setFont(QFontDatabase::systemFont(QFontDatabase::SmallestReadableFont));
    globalViewPropsLabel->setWordWrap(true);
    globalViewPropsLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    m_localViewProps = new QRadioButton(i18nc("@option:radio", "Remember display style for each folder"));
    QLabel *localViewPropsLabel = new QLabel(i18nc("@info",
                                                   "Orcinus will add file system metadata to folders you change view properties for. If that is not possible, "
                                                   "a hidden .directory file is created instead."));
    localViewPropsLabel->setFont(QFontDatabase::systemFont(QFontDatabase::SmallestReadableFont));
    localViewPropsLabel->setWordWrap(true);
    localViewPropsLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    m_dynamicView = new QCheckBox(i18nc("option:check", "Use icons view mode for locations which mostly contain media files"));

    QButtonGroup *viewGroup = new QButtonGroup(this);
    viewGroup->addButton(m_globalViewProps);
    viewGroup->addButton(m_localViewProps);
    topLayout->addRow(i18nc("@title:group", "Display style: "), m_globalViewProps);
    topLayout->addRow(QString(), globalViewPropsLabel);
    topLayout->addRow(QString(), m_localViewProps);
    topLayout->addRow(QString(), localViewPropsLabel);
    topLayout->addRow(QString(), m_dynamicView);

    topLayout->addItem(new QSpacerItem(0, Dolphin::VERTICAL_SPACER_HEIGHT, QSizePolicy::Fixed, QSizePolicy::Fixed));

    // Browsing
    m_openArchivesAsFolder = new QCheckBox(i18nc("@option:check", "Browse compressed files as folders"));
    m_autoExpandFolders = new QCheckBox(i18nc("option:check", "Open folders during drag operations"));
    // Whale: #30
    m_openCreatedFolders = new QCheckBox(i18nc("@option:check", "Open newly created folders"));
    m_openCreatedFolders->setToolTip(i18nc("@info:tooltip", "After creating a folder with Create New, the view goes into it instead of selecting it."));
    topLayout->addRow(i18nc("@title:group", "Browsing: "), m_openArchivesAsFolder);
    topLayout->addRow(QString(), m_autoExpandFolders);
    topLayout->addRow(QString(), m_openCreatedFolders);

    topLayout->addItem(new QSpacerItem(0, Dolphin::VERTICAL_SPACER_HEIGHT, QSizePolicy::Fixed, QSizePolicy::Fixed));

    // Whale: copies into their own folder (#31)
    m_pasteRenameAutomatically = new QCheckBox(i18nc("@option:check", "Rename copies in their own folder automatically"));
    m_pasteRenameAutomatically->setToolTip(i18nc("@info:tooltip",
                                                 "Pasting copied items into the folder they come from, and Duplicate, give the copies a new "
                                                 "name from the template instead of asking."));
    m_pasteRenameTemplate = new QLineEdit;
    m_pasteRenameTemplate->setToolTip(xi18nc("@info:tooltip",
                                             "<para>A run of <icode>#</icode> is a counter, padded with zeros to its length; the first free "
                                             "number is taken.</para><para>Without <icode>#</icode>, a number is added only when the name is "
                                             "taken.</para>"));
    m_pasteRenamePosition = new QComboBox;
    m_pasteRenamePosition->addItem(i18nc("@item:inlistbox where the name template goes", "Before the extension"));
    m_pasteRenamePosition->addItem(i18nc("@item:inlistbox where the name template goes", "After the whole name"));
    m_pasteRenameExample = new QLabel;
    m_pasteRenameExample->setTextFormat(Qt::PlainText);
    topLayout->addRow(i18nc("@title:group", "Pasting: "), m_pasteRenameAutomatically);
    topLayout->addRow(i18nc("@label:textbox", "Name template:"), m_pasteRenameTemplate);
    topLayout->addRow(i18nc("@label:listbox", "Position:"), m_pasteRenamePosition);
    topLayout->addRow(QString(), m_pasteRenameExample);

    topLayout->addItem(new QSpacerItem(0, Dolphin::VERTICAL_SPACER_HEIGHT, QSizePolicy::Fixed, QSizePolicy::Fixed));

#if HAVE_BALOO
    // 'Show tooltips'
    m_showToolTips = new QCheckBox(i18nc("@option:check", "Show item information on hover"));
    topLayout->addRow(i18nc("@title:group", "Miscellaneous: "), m_showToolTips);
#endif

    // 'Show selection marker'
    m_showSelectionToggle = new QCheckBox(i18nc("@option:check", "Show selection marker"));
#if HAVE_BALOO
    topLayout->addRow(QString(), m_showSelectionToggle);
#else
    topLayout->addRow(i18nc("@title:group", "Miscellaneous: "), m_showSelectionToggle);
#endif

    // 'Inline renaming of items'
    m_renameInline = new QCheckBox(i18nc("option:check", "Rename single items inline"));
    m_renameInline->setToolTip(i18n("Renaming multiple items is always done with a dialog window."));
    topLayout->addRow(QString(), m_renameInline);

    m_hideXtrashFiles = new QCheckBox(i18nc("option:check", "Also hide backup files while hiding hidden files"));
    QMimeDatabase db;
    QMimeType mime = db.mimeTypeForName(QStringLiteral("application/x-trash"));
    m_hideXtrashFiles->setToolTip(i18nc("@info:tooltip %1 are the file patterns for mimetype application/x-trash",
                                        "Backup files are the files whose mime-type is application/x-trash, patterns: %1",
                                        (mime.globPatterns().join(", "))));
    topLayout->addRow(QString(), m_hideXtrashFiles);

    // --------------------- //
    // START double click view background

    // list of actions allowed to be triggered by double click
    // actions were selected based on their usefulness of being triggered with the mouse
    // clang-format off
    QStringList allowedActions{"new_tab",
                               "file_new",
                               "show_places_panel",
                               "show_information_panel",
                               "show_folders_panel",
                               "show_terminal_panel",
                               "open_terminal",
                               "go_up",
                               "go_back",
                               "go_home",
                               "view_redisplay",
                               "split_view",
                               "edit_select_all",
                               "toggle_selection_mode",
                               "create_dir",
                               "create_file",
                               "show_preview",
                               "show_hidden_files",
                               "group_by",
                               "view_properties"};
    // clang-format on

    // create actions combo-box and add actions
    m_doubleClickViewComboBox = new QComboBox();
    m_doubleClickViewComboBox->setAccessibleDescription(i18nc("Accessible description for combobox with actions of double click view background setting",
                                                              "Action to trigger when double clicking view background"));
    // i18n: Completes the sentence "Double-click triggers [Nothing]".
    m_doubleClickViewComboBox->addItem(QIcon::fromTheme("empty"), i18nc("@item:inlistbox", "Nothing"), QStringLiteral("none"));
    m_doubleClickViewComboBox->addItem(QIcon::fromTheme("list-add"), i18nc("@item:inlistbox", "Custom Command"), customCommand);
    m_doubleClickViewComboBox->insertSeparator(2);

    DolphinMainWindow *mainWindow = qobject_cast<DolphinMainWindow *>(QApplication::activeWindow());

    if (mainWindow != nullptr) {
        KActionCollection *actions = mainWindow->actionCollection();
        // get the allowed actions from actionCollection and add them to the combobox
        for (const QString &actionName : allowedActions) {
            QAction *action = actions->action(actionName);
            if (action == nullptr) {
                qCWarning(DolphinDebug) << QStringLiteral("Double click view: action `%1` was not found").arg(actionName);
                continue;
            }

            QString actionText = action->text();
            // remove ampersand used to define the action's shortcut
            actionText.remove(QLatin1Char('&'));
            m_doubleClickViewComboBox->addItem(action->icon(), actionText, action->objectName());
        }
    }
    // i18n: This sentence is incomplete because the user can choose an action that is triggered in a combobox that will appear directly after "triggers".
    // (While using a left-to-right language it will be to the right of "triggers", in a right-to-left layout it will be to the left.)
    // So please try to keep this translation in a way that it is a complete sentence when reading the content of the combobox as part of the sentence.
    // There can be many possible actions in the combobox. The default is "Nothing". Other actions are "New Tab", "Create Folder", "Show Hidden Files", …
    QLabel *doubleClickViewLabel{new QLabel(i18nc("@info", "Double-click triggers"))};
    QHBoxLayout *doubleClickViewHLayout{new QHBoxLayout()};
    QWidget *doubleClickViewWidget{new QWidget()};
    doubleClickViewWidget->setLayout(doubleClickViewHLayout);
    doubleClickViewHLayout->addWidget(doubleClickViewLabel);
    doubleClickViewHLayout->setContentsMargins(0, 0, 0, 0);
    doubleClickViewHLayout->addWidget(m_doubleClickViewComboBox);
    QLabel *backgroundLabel{new QLabel(i18nc("@title:group", "Background: "))};
    backgroundLabel->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::MinimumExpanding);
    topLayout->addRow(backgroundLabel, doubleClickViewWidget);

    m_doubleClickViewCustomAction = new QLineEdit();
    m_doubleClickViewCustomAction->setAccessibleDescription(
        i18nc("Accessible description for custom command text field of double click view background setting",
              "Enter custom command to trigger when double clicking view background"));
    m_doubleClickViewCustomAction->setPlaceholderText(i18nc("@info:placeholder for terminal command", "Command…"));
    topLayout->addRow(QString(), m_doubleClickViewCustomAction);

    m_doubleClickViewCustomActionInfo = new QLabel(i18nc("@label",
                                                         "Use {path} to get the path of the current folder. "
                                                         "Example: dolphin {path}"));
    m_doubleClickViewCustomActionInfo->setFont(QFontDatabase::systemFont(QFontDatabase::SmallestReadableFont));
    m_doubleClickViewCustomActionInfo->setWordWrap(true);
    m_doubleClickViewCustomActionInfo->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_doubleClickViewCustomActionInfo->hide();
    m_doubleClickViewCustomActionInfo->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard
                                                               | Qt::LinksAccessibleByKeyboard); // for accessibility
    topLayout->addRow(QString(), m_doubleClickViewCustomActionInfo);
    // END double click view background
    // --------------------- //

    // make sure the labels don't expand too much
    for (auto label : {localViewPropsLabel, globalViewPropsLabel}) {
        label->setSizePolicy(QSizePolicy(QSizePolicy::Fixed, QSizePolicy::Minimum));
        label->setMinimumWidth(m_dynamicView->width());
    }

    loadSettings();

    connect(m_localViewProps, &QRadioButton::toggled, this, &GeneralViewSettingsPage::changed);
    connect(m_globalViewProps, &QRadioButton::toggled, this, &GeneralViewSettingsPage::changed);

    connect(m_openArchivesAsFolder, &QCheckBox::toggled, this, &GeneralViewSettingsPage::changed);
    connect(m_autoExpandFolders, &QCheckBox::toggled, this, &GeneralViewSettingsPage::changed);
    connect(m_openCreatedFolders, &QCheckBox::toggled, this, &GeneralViewSettingsPage::changed);
    connect(m_pasteRenameAutomatically, &QCheckBox::toggled, this, &GeneralViewSettingsPage::changed);
    connect(m_pasteRenameAutomatically, &QCheckBox::toggled, this, &GeneralViewSettingsPage::updatePasteRenameExample);
    connect(m_pasteRenameTemplate, &QLineEdit::textChanged, this, &GeneralViewSettingsPage::changed);
    connect(m_pasteRenameTemplate, &QLineEdit::textChanged, this, &GeneralViewSettingsPage::updatePasteRenameExample);
    connect(m_pasteRenamePosition, &QComboBox::currentIndexChanged, this, &GeneralViewSettingsPage::changed);
    connect(m_pasteRenamePosition, &QComboBox::currentIndexChanged, this, &GeneralViewSettingsPage::updatePasteRenameExample);
#if HAVE_BALOO
    connect(m_showToolTips, &QCheckBox::toggled, this, &GeneralViewSettingsPage::changed);
#endif
    connect(m_showSelectionToggle, &QCheckBox::toggled, this, &GeneralViewSettingsPage::changed);
    connect(m_renameInline, &QCheckBox::toggled, this, &GeneralViewSettingsPage::changed);
    connect(m_hideXtrashFiles, &QCheckBox::toggled, this, &GeneralViewSettingsPage::changed);
    connect(m_dynamicView, &QCheckBox::toggled, this, &GeneralViewSettingsPage::changed);
    connect(m_doubleClickViewCustomAction, &QLineEdit::textChanged, this, &GeneralViewSettingsPage::changed);
    connect(m_doubleClickViewComboBox, qOverload<int>(&QComboBox::currentIndexChanged), this, &GeneralViewSettingsPage::changed);
    connect(m_doubleClickViewComboBox, qOverload<int>(&QComboBox::currentIndexChanged), this, &GeneralViewSettingsPage::updateCustomActionVisibility);
}

GeneralViewSettingsPage::~GeneralViewSettingsPage() = default;

void GeneralViewSettingsPage::applySettings()
{
    GeneralSettings *settings = GeneralSettings::self();
    ViewProperties props(m_url); // read current view properties
    const bool switchesToGlobalViewProps = m_globalViewProps->isChecked() && !settings->globalViewProps();
    const bool useGlobalViewProps = m_globalViewProps->isChecked();
    settings->setGlobalViewProps(useGlobalViewProps);
#if HAVE_BALOO
    settings->setShowToolTips(m_showToolTips->isChecked());
#endif
    settings->setShowSelectionToggle(m_showSelectionToggle->isChecked());
    settings->setRenameInline(m_renameInline->isChecked());
    settings->setHideXTrashFile(m_hideXtrashFiles->isChecked());
    settings->setDynamicView(m_dynamicView->isChecked());
    settings->setAutoExpandFolders(m_autoExpandFolders->isChecked());
    settings->setOpenCreatedFolders(m_openCreatedFolders->isChecked());
    settings->setPasteRenameAutomatically(m_pasteRenameAutomatically->isChecked());
    settings->setPasteRenameTemplate(m_pasteRenameTemplate->text());
    settings->setPasteRenamePosition(m_pasteRenamePosition->currentIndex() == 1 ? GeneralSettings::EnumPasteRenamePosition::AfterName
                                                                                : GeneralSettings::EnumPasteRenamePosition::BeforeExtension);
    settings->setBrowseThroughArchives(m_openArchivesAsFolder->isChecked());
    settings->setDoubleClickViewCustomAction(m_doubleClickViewCustomAction->text());
    settings->setDoubleClickViewAction(m_doubleClickViewComboBox->currentData().toString());
    settings->save();
    if (useGlobalViewProps && !props.hasSpecialDefaultViewSettings()) {
        // Remember the global view properties by applying the current view properties. An empty url
        // holds the properties every folder starts from, whichever folder this page was opened on.
        // A folder that comes with a style of its own does not say what the others start from, so
        // the trash does not hand every folder the column for the time a file was deleted.
        ViewProperties globalProps{QUrl()};
        globalProps.setDirProperties(props);
        if (switchesToGlobalViewProps) {
            // Whale: the right view starts from the same style. Once one style for all folders is
            // on, it keeps its own, so applying the page again does not hand it the left one.
            ViewProperties rightProps{QUrl(), DolphinView::PanelRole::Right};
            rightProps.setDirProperties(props);
        }
    }
}

void GeneralViewSettingsPage::restoreDefaults()
{
    GeneralSettings *settings = GeneralSettings::self();
    settings->useDefaults(true);
    loadSettings();
    settings->useDefaults(false);
}

void GeneralViewSettingsPage::loadSettings()
{
    const bool useGlobalViewProps = GeneralSettings::globalViewProps();
    m_openArchivesAsFolder->setChecked(GeneralSettings::browseThroughArchives());
    m_autoExpandFolders->setChecked(GeneralSettings::autoExpandFolders());
    m_openCreatedFolders->setChecked(GeneralSettings::openCreatedFolders());
    m_pasteRenameAutomatically->setChecked(GeneralSettings::pasteRenameAutomatically());
    m_pasteRenameTemplate->setText(GeneralSettings::pasteRenameTemplate());
    m_pasteRenamePosition->setCurrentIndex(GeneralSettings::pasteRenamePosition() == GeneralSettings::EnumPasteRenamePosition::AfterName ? 1 : 0);
    updatePasteRenameExample();
#if HAVE_BALOO
    m_showToolTips->setChecked(GeneralSettings::showToolTips());
#endif
    m_showSelectionToggle->setChecked(GeneralSettings::showSelectionToggle());
    m_renameInline->setChecked(GeneralSettings::renameInline());
    m_hideXtrashFiles->setChecked(GeneralSettings::hideXTrashFile());
    m_dynamicView->setChecked(GeneralSettings::dynamicView());

    m_localViewProps->setChecked(!useGlobalViewProps);
    m_globalViewProps->setChecked(useGlobalViewProps);
    int index = m_doubleClickViewComboBox->findData(GeneralSettings::doubleClickViewAction());
    m_doubleClickViewComboBox->setCurrentIndex((index == -1) ? 0 : index);
    m_doubleClickViewCustomAction->setText(GeneralSettings::doubleClickViewCustomAction());
    updateCustomActionVisibility(m_doubleClickViewComboBox->currentIndex());
}

void GeneralViewSettingsPage::updatePasteRenameExample()
{
    const bool enabled = m_pasteRenameAutomatically->isChecked();
    m_pasteRenameTemplate->setEnabled(enabled);
    m_pasteRenamePosition->setEnabled(enabled);
    m_pasteRenameExample->setEnabled(enabled);

    const QString nameTemplate = m_pasteRenameTemplate->text();
    const QString error = CopyNameTemplate::validationError(nameTemplate);
    if (!error.isEmpty()) {
        m_pasteRenameExample->setText(error);
        return;
    }
    const auto position = m_pasteRenamePosition->currentIndex() == 1 ? CopyNameTemplate::Position::AfterName : CopyNameTemplate::Position::BeforeExtension;
    const QString fileName = i18nc("@info example file name for the name template; keep the extension", "photo.jpg");
    const QString copyName = CopyNameTemplate(nameTemplate, position).freeName(fileName, false, [](const QString &) {
        return false;
    });
    m_pasteRenameExample->setText(i18nc("@info %1 is a file name, %2 the name of its copy", "Example: %1 → %2", fileName, copyName));
}

void GeneralViewSettingsPage::updateCustomActionVisibility(int doubleClickViewComboBoxCurrentIndex)
{
    auto data = m_doubleClickViewComboBox->itemData(doubleClickViewComboBoxCurrentIndex, Qt::UserRole);
    m_doubleClickViewCustomAction->setVisible(data == customCommand);
    m_doubleClickViewCustomActionInfo->setVisible(data == customCommand);
}

#include "moc_generalviewsettingspage.cpp"
