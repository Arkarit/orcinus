/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "whaleaicanvaspanel.h"
#include "whaleaidebug.h"

#include "whaleaicanvasmedia.h"
#include "whaleaicanvasmodel.h"
#include "whaleaicanvassettings.h"
#include "whaleaiquickwidget.h"
#include "whaleaitoolbackend.h"
#include "whaleaitooltab.h"

#include <KIO/JobUiDelegateFactory>
#include <KIO/OpenUrlJob>
#include <KLocalizedString>
#include <KMessageBox>

#include <QActionGroup>
#include <QApplication>
#include <QDesktopServices>
#include <QDir>
#include <QIcon>
#include <QMenu>
#include <QPainter>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickImageProvider>
#include <QStyle>
#include <QTabBar>
#include <QTabWidget>
#include <QToolButton>
#include <QVBoxLayout>

namespace
{
/** "image://icon/<name>": an icon of the theme, as the file list shows MIME types. */
class IconProvider : public QQuickImageProvider
{
public:
    IconProvider()
        : QQuickImageProvider(QQuickImageProvider::Pixmap)
    {
    }
    QPixmap requestPixmap(const QString &id, QSize *size, const QSize &requestedSize) override
    {
        const int extent = requestedSize.isValid() ? std::max(requestedSize.width(), requestedSize.height()) : 22;
        QPixmap pixmap = QIcon::fromTheme(id, QIcon::fromTheme(QStringLiteral("unknown"))).pixmap(extent, extent);
        if (pixmap.isNull()) {
            // No icon theme (tests, minimal desktops): an empty space keeps the rows aligned.
            pixmap = QPixmap(extent, extent);
            pixmap.fill(Qt::transparent);
        }
        if (size) {
            *size = pixmap.size();
        }
        return pixmap;
    }
};

void registerTypes()
{
    static bool registered = false;
    if (registered) {
        return;
    }
    registered = true;
    qmlRegisterType<WhaleAiCanvasVideo>("org.kde.orcinus.canvas", 1, 0, "VideoOutput");
    qmlRegisterUncreatableType<WhaleAiCanvasPlayer>("org.kde.orcinus.canvas", 1, 0, "Player", QStringLiteral("Given by the canvas"));
}
}

/**
 * The pin of a kept tool, at the start of its tab. Breeze centers a tab's left button along a
 * vertical tab, on top of the title, although the tab bar keeps room for it at the start.
 */
class KeptPin : public QToolButton
{
public:
    explicit KeptPin(QTabBar *bar)
        : QToolButton(bar)
        , m_bar(bar)
    {
        setAutoRaise(true);
    }

protected:
    void moveEvent(QMoveEvent *event) override
    {
        QToolButton::moveEvent(event);
        // Each layout of the tab bar moves the pin to the place the style wants.
        moveToStart();
    }

    void paintEvent(QPaintEvent *event) override
    {
        if (underMouse() || isDown() || hasFocus()) {
            QToolButton::paintEvent(event);
            return;
        }
        // Breeze fills tool buttons in a tab bar with the window color, a box on inactive tabs.
        QPainter painter(this);
        QRect iconRect(QPoint(), iconSize());
        iconRect.moveCenter(rect().center());
        icon().paint(&painter, iconRect);
    }

private:
    void moveToStart()
    {
        const QTabBar::Shape shape = m_bar->shape();
        const bool west = shape == QTabBar::RoundedWest || shape == QTabBar::TriangularWest;
        const bool east = shape == QTabBar::RoundedEast || shape == QTabBar::TriangularEast;
        if (!west && !east) {
            return;
        }
        for (int i = 0; i < m_bar->count(); ++i) {
            if (m_bar->tabButton(i, QTabBar::LeftSide) == this) {
                const QRect tab = m_bar->tabRect(i);
                const int margin = style()->pixelMetric(QStyle::PM_TabBarTabHSpace, nullptr, m_bar) / 2;
                // The titles read upwards on the left side, downwards on the right one.
                move(x(), west ? tab.bottom() + 1 - margin - height() : tab.top() + margin);
                return;
            }
        }
    }

    QTabBar *const m_bar;
};

/**
 * The tabs of the canvas. QTabWidget has corner widgets only next to horizontal tabs; here the
 * button is in the column of vertical tabs as well, at its bottom end.
 */
class WhaleAiCanvasTabs : public QTabWidget
{
public:
    using QTabWidget::QTabWidget;

    void setButton(QWidget *button)
    {
        m_button = button;
        updateButton();
    }

    void setSide(TabPosition side)
    {
        setTabPosition(side);
        updateButton();
    }

protected:
    bool event(QEvent *event) override
    {
        const bool result = QTabWidget::event(event);
        if (event->type() == QEvent::Resize || event->type() == QEvent::LayoutRequest || event->type() == QEvent::Show) {
            placeButton();
        }
        return result;
    }

private:
    bool isVertical() const
    {
        return tabPosition() == West || tabPosition() == East;
    }

    void updateButton()
    {
        if (!m_button) {
            return;
        }
        if (isVertical()) {
            if (cornerWidget(Qt::TopRightCorner) == m_button) {
                setCornerWidget(nullptr, Qt::TopRightCorner);
            }
            m_button->setParent(this);
        } else {
            tabBar()->setMaximumHeight(QWIDGETSIZE_MAX);
            setCornerWidget(m_button, Qt::TopRightCorner);
        }
        m_button->show();
        placeButton();
    }

    void placeButton()
    {
        if (!m_button || !isVertical()) {
            return;
        }
        // The tabs end above the button; more of them scroll.
        const QSize size = m_button->sizeHint();
        tabBar()->setMaximumHeight(std::max(0, height() - size.height()));
        m_button->setGeometry(QRect(QPoint(tabBar()->x() + (tabBar()->width() - size.width()) / 2, height() - size.height()), size));
        m_button->raise();
    }

    QWidget *m_button = nullptr;
};

WhaleAiCanvasPanel::WhaleAiCanvasPanel(QWidget *parent)
    : Panel(parent)
    , m_model(new WhaleAiCanvasModel(this))
    , m_player(new WhaleAiCanvasPlayer(this))
    , m_tabs(new WhaleAiCanvasTabs(this))
    , m_canvas(new WhaleAiQuickWidget)
    , m_toolsButton(new QToolButton(this))
{
    Q_INIT_RESOURCE(whaleaicanvas);
    registerTypes();
    m_canvas->setObjectName(QStringLiteral("aiCanvas"));
    m_canvas->engine()->addImageProvider(QStringLiteral("icon"), new IconProvider);
    QQmlContext *context = m_canvas->rootContext();
    context->setContextProperty(QStringLiteral("canvasModel"), m_model);
    context->setContextProperty(QStringLiteral("canvasPlayer"), m_player);
    context->setContextProperty(QStringLiteral("canvasPanel"), this);
    context->setContextProperty(
        QStringLiteral("canvasTexts"),
        QVariantMap{
            {QStringLiteral("empty"),
             i18nc("@info placeholder of the AI canvas", "The AI agent shows its work here: images it made, files it found, sounds, videos, texts.")},
            {QStringLiteral("before"), i18nc("@label left side of a comparison", "Before")},
            {QStringLiteral("after"), i18nc("@label right side of a comparison", "After")},
            {QStringLiteral("open"), i18nc("@action:button open a file in another program", "Open")},
            {QStringLiteral("play"), i18nc("@action:button", "Play")},
            {QStringLiteral("pause"), i18nc("@action:button", "Pause")},
            {QStringLiteral("noPlayer"), i18nc("@info", "Orcinus was built without a player (libmpv).")},
            {QStringLiteral("noVideo"), i18nc("@info", "Videos cannot be shown here when Qt Quick does not use OpenGL; the sound still plays.")},
            {QStringLiteral("failed"), i18nc("@info", "Could not be played.")},
            // %1 is filled in by the QML.
            {QStringLiteral("newestIn"), i18nc("@info %1 is a folder", "Newest in %1", QStringLiteral("%1"))},
            {QStringLiteral("nothingYet"), i18nc("@info", "No image or video in this folder yet.")},
        });
    m_canvas->setSource(QUrl(QStringLiteral("qrc:/orcinus/ai/canvas/Canvas.qml")));

    m_tabs->setDocumentMode(true);
    m_tabs->setTabsClosable(true);
    m_tabs->setMovable(false);
    // Many tools in a narrow dock: the titles shorten first, then arrows scroll the tabs; the
    // Tools menu lists them all.
    m_tabs->setElideMode(Qt::ElideRight);
    m_tabs->setUsesScrollButtons(true);
    m_tabs->addTab(m_canvas, QIcon::fromTheme(QStringLiteral("view-preview")), i18nc("@title:tab the AI canvas", "Canvas"));
    // The canvas itself stays.
    m_tabs->tabBar()->setTabButton(0, QTabBar::RightSide, nullptr);
    m_tabs->tabBar()->setTabButton(0, QTabBar::LeftSide, nullptr);
    connect(m_tabs, &QTabWidget::tabCloseRequested, this, [this](int index) {
        if (auto tab = qobject_cast<WhaleAiToolTab *>(m_tabs->widget(index))) {
            closeTool(tab->id());
        }
    });
    // Back with the next start (restoreTools()).
    connect(m_tabs, &QTabWidget::currentChanged, this, &WhaleAiCanvasPanel::saveTabs);
    m_tabs->tabBar()->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_tabs->tabBar(), &QWidget::customContextMenuRequested, this, &WhaleAiCanvasPanel::showTabMenu);

    // Tools (CV2): the ones in the tools folder, opened in tabs of their own.
    m_toolsButton->setObjectName(QStringLiteral("aiCanvasTools"));
    m_toolsButton->setIcon(QIcon::fromTheme(QStringLiteral("tools")));
    m_toolsButton->setToolTip(i18nc("@info:tooltip", "Tools"));
    m_toolsButton->setAutoRaise(true);
    m_toolsButton->setPopupMode(QToolButton::InstantPopup);
    auto toolsMenu = new QMenu(m_toolsButton);
    m_toolsButton->setMenu(toolsMenu);
    connect(toolsMenu, &QMenu::aboutToShow, this, &WhaleAiCanvasPanel::fillToolsMenu);
    m_tabs->setButton(m_toolsButton);
    m_confirmKeep = [this](const WhaleAiTool &tool, const QStringList &details) {
        return KMessageBox::questionTwoActionsList(this,
                                                   xi18nc("@info",
                                                          "<para>Keep the tool <emphasis>%1</emphasis> on the canvas?</para>"
                                                          "<para>It then starts by itself with Orcinus, also without the AI agent. A tool "
                                                          "works with your files through Orcinus, so its changes can be undone, "
                                                          "but like any program it is not locked in: keep only tools you "
                                                          "trust.</para>",
                                                          tool.name),
                                                   details,
                                                   i18nc("@title:window", "Keep Tool"),
                                                   KGuiItem(i18nc("@action:button", "Keep Tool"), QStringLiteral("window-pin")),
                                                   KStandardGuiItem::cancel())
            == KMessageBox::PrimaryAction;
    };

    auto layout = new QVBoxLayout(this);
    // Some room to the dock's edges, more at the sides.
    layout->setContentsMargins(8, 4, 8, 4);
    layout->addWidget(m_tabs);
    setFocusProxy(m_canvas);
    WhaleAiCanvasPanel::readSettings();
}

WhaleAiCanvasPanel::~WhaleAiCanvasPanel()
{
    // Tabs going with the panel are no closing by the user: what was open stays saved.
    disconnect(m_tabs, nullptr, this, nullptr);
    m_restoring = true;
    // The QML refers to the model and the player: it goes first.
    delete m_canvas;
}

WhaleAiCanvasModel *WhaleAiCanvasPanel::model() const
{
    return m_model;
}

WhaleAiCanvasPlayer *WhaleAiCanvasPanel::player() const
{
    return m_player;
}

WhaleAiQuickWidget *WhaleAiCanvasPanel::canvasWidget() const
{
    return m_canvas;
}

QStringList WhaleAiCanvasPanel::qmlErrors() const
{
    QStringList errors;
    for (const QQmlError &error : m_canvas->errors()) {
        errors.append(error.toString());
    }
    return errors;
}

void WhaleAiCanvasPanel::readSettings()
{
    switch (WhaleAiCanvasSettings::tabPosition()) {
    case WhaleAiCanvasSettings::EnumTabPosition::Top:
        m_tabs->setSide(QTabWidget::North);
        break;
    case WhaleAiCanvasSettings::EnumTabPosition::Right:
        m_tabs->setSide(QTabWidget::East);
        break;
    case WhaleAiCanvasSettings::EnumTabPosition::Bottom:
        m_tabs->setSide(QTabWidget::South);
        break;
    default:
        m_tabs->setSide(QTabWidget::West);
    }
}

void WhaleAiCanvasPanel::clear()
{
    m_player->stop();
    m_model->clear();
}

void WhaleAiCanvasPanel::activate(const QString &url)
{
    const QUrl target(url);
    if (target.isLocalFile()) {
        Q_EMIT localUrlActivated(target);
    }
}

void WhaleAiCanvasPanel::openExternally(const QString &url)
{
    auto job = new KIO::OpenUrlJob(QUrl(url));
    job->setUiDelegate(KIO::createDefaultJobUiDelegate(KJobUiDelegate::AutoHandlingEnabled, this));
    job->start();
}

void WhaleAiCanvasPanel::openLink(const QString &link)
{
    const QUrl url(link);
    if (url.isLocalFile()) {
        Q_EMIT localUrlActivated(url);
    } else if (url.scheme() == QLatin1String("http") || url.scheme() == QLatin1String("https")) {
        QDesktopServices::openUrl(url);
    }
}

// ---- tools ----

void WhaleAiCanvasPanel::setToolStore(const WhaleAiToolStore &store)
{
    m_store = store;
}

const WhaleAiToolStore &WhaleAiCanvasPanel::toolStore() const
{
    return m_store;
}

void WhaleAiCanvasPanel::setExampleRoots(const QStringList &roots)
{
    m_exampleRoots = roots;
}

void WhaleAiCanvasPanel::setToolHost(const WhaleAiToolHost &host)
{
    m_host = host;
}

void WhaleAiCanvasPanel::setKeepConfirmation(const std::function<bool(const WhaleAiTool &, const QStringList &)> &confirm)
{
    m_confirmKeep = confirm;
}

WhaleAiToolTab *WhaleAiCanvasPanel::toolTab(const QString &id) const
{
    for (int i = 1; i < m_tabs->count(); ++i) {
        auto tab = qobject_cast<WhaleAiToolTab *>(m_tabs->widget(i));
        if (tab && tab->id() == id) {
            return tab;
        }
    }
    return nullptr;
}

QStringList WhaleAiCanvasPanel::openTools() const
{
    QStringList ids;
    for (int i = 1; i < m_tabs->count(); ++i) {
        if (auto tab = qobject_cast<WhaleAiToolTab *>(m_tabs->widget(i))) {
            ids.append(tab->id());
        }
    }
    return ids;
}

WhaleAiToolTab *WhaleAiCanvasPanel::addToolTab(const WhaleAiTool &tool)
{
    auto tab = new WhaleAiToolTab(tool, m_store, m_host);
    m_tabs->addTab(tab, QString());
    connect(tab, &WhaleAiToolTab::keepRequested, this, [this, tab] {
        keepTool(tab->id());
    });
    connect(tab, &WhaleAiToolTab::trustRequested, this, [this, tab] {
        if (keepTool(tab->id())) {
            tab->load();
        }
    });
    connect(tab, &WhaleAiToolTab::removeRequested, this, [this, tab] {
        const QString id = tab->id();
        unkeepTool(id);
        closeTool(id);
    });
    connect(tab, &WhaleAiToolTab::loaded, this, [this, tab] {
        updateToolTab(tab);
    });
    updateToolTab(tab);
    saveTabs();
    return tab;
}

void WhaleAiCanvasPanel::updateToolTab(WhaleAiToolTab *tab)
{
    const int index = m_tabs->indexOf(tab);
    if (index < 0) {
        return;
    }
    const WhaleAiTool &tool = tab->tool();
    const bool kept = m_store.pinned().contains(tool.id);
    m_tabs->setTabText(index, tool.name);
    m_tabs->setTabIcon(index, QIcon::fromTheme(tool.icon, QIcon::fromTheme(QStringLiteral("tools"))));
    m_tabs->setTabToolTip(index, kept ? i18nc("@info:tooltip %1 is a tool's description", "%1\nKept on the canvas", tool.description) : tool.description);
    tab->setKept(kept);
    // A pin before the icon of a kept tool; a click on it does not keep it any more.
    QTabBar *bar = m_tabs->tabBar();
    QWidget *pin = bar->tabButton(index, QTabBar::LeftSide);
    if (kept && !pin) {
        auto button = new KeptPin(bar);
        button->setObjectName(QStringLiteral("keptPin"));
        const int size = style()->pixelMetric(QStyle::PM_SmallIconSize, nullptr, this) * 3 / 4;
        button->setIconSize(QSize(size, size));
        button->setIcon(QIcon::fromTheme(QStringLiteral("window-pin")));
        button->setToolTip(i18nc("@info:tooltip", "Kept on the canvas: starts with Orcinus. Click to no longer keep it."));
        const QString id = tool.id;
        connect(button, &QToolButton::clicked, this, [this, id] {
            unkeepTool(id);
        });
        bar->setTabButton(index, QTabBar::LeftSide, button);
    } else if (!kept && pin) {
        bar->setTabButton(index, QTabBar::LeftSide, nullptr);
        pin->deleteLater();
    }
}

void WhaleAiCanvasPanel::restoreTools()
{
    // The tabs as they were; before they were saved, the kept tools.
    const QStringList ids = m_store.hasOpenTabs() ? m_store.openTabs() : m_store.pinned();
    const QString current = m_store.currentTab();
    m_restoring = true;
    for (const QString &id : ids) {
        if (toolTab(id)) {
            continue;
        }
        const auto tool = m_store.tool(id);
        if (!tool) {
            continue; // gone since
        }
        WhaleAiToolTab *tab = addToolTab(*tool);
        if (!m_store.pinned().contains(id)) {
            // Not kept, not trusted: it runs when the user says so.
            tab->waitForStart();
        } else if (!m_store.isTrusted(id)) {
            tab->block(i18nc("@info %1 is the name of a tool",
                             "“%1” changed since you kept it. It does not run until you have looked at it and keep it again.",
                             tool->name));
        }
    }
    if (WhaleAiToolTab *tab = current.isEmpty() ? nullptr : toolTab(current)) {
        m_tabs->setCurrentWidget(tab);
    }
    m_restoring = false;
    saveTabs();
}

void WhaleAiCanvasPanel::saveTabs()
{
    if (m_restoring) {
        return;
    }
    const auto tab = qobject_cast<WhaleAiToolTab *>(m_tabs->currentWidget());
    m_store.setOpenTabs(openTools(), tab ? tab->id() : QString());
}

QString WhaleAiCanvasPanel::openTool(const QString &id)
{
    if (WhaleAiToolTab *tab = toolTab(id)) {
        m_tabs->setCurrentWidget(tab);
        return QString();
    }
    QString error;
    const auto tool = m_store.tool(id, &error);
    if (!tool) {
        return error;
    }
    WhaleAiToolTab *tab = addToolTab(*tool);
    // A kept tool whose files changed waits for the user, also when opened again.
    if (m_store.pinned().contains(id) && !m_store.isTrusted(id)) {
        tab->block(i18nc("@info %1 is the name of a tool",
                         "“%1” changed since you kept it. It does not run until you have looked at it and keep it again.",
                         tool->name));
    }
    m_tabs->setCurrentWidget(tab);
    return QString();
}

bool WhaleAiCanvasPanel::closeTool(const QString &id)
{
    WhaleAiToolTab *tab = toolTab(id);
    if (!tab) {
        return false;
    }
    m_tabs->removeTab(m_tabs->indexOf(tab));
    saveTabs();
    // The backend ends in the background; only quitting Orcinus waits for it.
    if (tab->backend()) {
        tab->backend()->stop();
    }
    delete tab;
    return true;
}

QStringList WhaleAiCanvasPanel::keepDetails(const WhaleAiTool &tool) const
{
    QStringList details;
    details.append(i18nc("@item %1 is a folder", "Folder: %1", tool.folder));
    for (const QString &file : m_store.files(tool.id)) {
        details.append(i18nc("@item a file of a tool", "File: %1", file));
    }
    if (!tool.backend.isEmpty()) {
        details.append(
            i18nc("@item %1 is a command", "Runs: %1", tool.backend.value(QLatin1String("command")).toVariant().toStringList().join(QLatin1Char(' '))));
    }
    for (const QString &target : tool.writes) {
        details.append(i18nc("@item %1 is where a tool writes, as the tool says", "Writes to: %1", target));
    }
    return details;
}

bool WhaleAiCanvasPanel::keepTool(const QString &id)
{
    const auto tool = m_store.tool(id);
    if (!tool || !m_confirmKeep || !m_confirmKeep(*tool, keepDetails(*tool))) {
        return false;
    }
    m_store.pin(id);
    if (WhaleAiToolTab *tab = toolTab(id)) {
        updateToolTab(tab);
    }
    return true;
}

void WhaleAiCanvasPanel::unkeepTool(const QString &id)
{
    m_store.unpin(id);
    // Back to where it was before it was kept: the hint to keep it shows again.
    m_store.resetKeepHint(id);
    if (WhaleAiToolTab *tab = toolTab(id)) {
        updateToolTab(tab);
    }
}

void WhaleAiCanvasPanel::contextChanged()
{
    for (int i = 1; i < m_tabs->count(); ++i) {
        if (auto tab = qobject_cast<WhaleAiToolTab *>(m_tabs->widget(i))) {
            tab->notifyContextChanged();
        }
    }
}

void WhaleAiCanvasPanel::fillToolsMenu()
{
    QMenu *menu = m_toolsButton->menu();
    menu->clear();
    // clear() leaves the submenus of the last time.
    qDeleteAll(menu->findChildren<QMenu *>(Qt::FindDirectChildrenOnly));
    // What is open first, in the order of the tabs, checked; a click shows it.
    for (int i = 0; i < m_tabs->count(); ++i) {
        QAction *action = menu->addAction(m_tabs->tabIcon(i), m_tabs->tabText(i));
        action->setObjectName(QStringLiteral("openTab"));
        action->setToolTip(m_tabs->tabToolTip(i));
        action->setCheckable(true);
        action->setChecked(true);
        if (i == m_tabs->currentIndex()) {
            QFont font = action->font();
            font.setBold(true);
            action->setFont(font);
        }
        QWidget *page = m_tabs->widget(i);
        connect(action, &QAction::triggered, this, [this, page] {
            if (m_tabs->indexOf(page) >= 0) {
                m_tabs->setCurrentWidget(page);
            }
        });
    }
    // Then the tools not open.
    const QStringList open = openTools();
    const QStringList ids = m_store.ids();
    bool separated = false;
    for (const QString &id : ids) {
        if (open.contains(id)) {
            continue;
        }
        // Read again: the manifest may be gone or half written since ids() (an agent at work).
        const auto tool = m_store.tool(id);
        if (!tool) {
            continue;
        }
        if (!separated) {
            menu->addSeparator();
            separated = true;
        }
        QAction *action = menu->addAction(QIcon::fromTheme(tool->icon, QIcon::fromTheme(QStringLiteral("tools"))), tool->name);
        action->setObjectName(QStringLiteral("tool"));
        action->setToolTip(tool->description);
        connect(action, &QAction::triggered, this, [this, id] {
            openTool(id);
        });
    }
    if (ids.isEmpty()) {
        menu->addSeparator();
        menu->addAction(i18nc("@item:inmenu", "No tools yet; ask the AI agent to make one"))->setEnabled(false);
    }
    menu->addSeparator();
    // Example tools Orcinus ships (user, 2026-11-21): copied into the user's tools on request.
    const QList<WhaleAiTool> examples = m_store.examples(m_exampleRoots);
    if (!examples.isEmpty()) {
        QMenu *examplesMenu = menu->addMenu(QIcon::fromTheme(QStringLiteral("list-add")), i18nc("@action:inmenu", "Add Example Tool"));
        examplesMenu->setObjectName(QStringLiteral("exampleTools"));
        for (const WhaleAiTool &example : examples) {
            QAction *action = examplesMenu->addAction(QIcon::fromTheme(example.icon, QIcon::fromTheme(QStringLiteral("tools"))), example.name);
            action->setObjectName(QStringLiteral("example-") + example.id);
            action->setToolTip(example.description);
            connect(action, &QAction::triggered, this, [this, example] {
                const QString error = m_store.addExample(example);
                if (!error.isEmpty()) {
                    qCWarning(WhaleAiDebug) << error;
                    return;
                }
                openTool(example.id);
            });
        }
    }
    QAction *folder = menu->addAction(QIcon::fromTheme(QStringLiteral("folder-open")), i18nc("@action:inmenu", "Show Tools Folder"));
    connect(folder, &QAction::triggered, this, [this] {
        QDir().mkpath(m_store.root());
        Q_EMIT localUrlActivated(QUrl::fromLocalFile(m_store.root()));
    });
    menu->addSeparator();
    addTabPositionMenu(menu);
}

void WhaleAiCanvasPanel::addTabPositionMenu(QMenu *menu)
{
    using Side = WhaleAiCanvasSettings::EnumTabPosition;
    QMenu *sidesMenu = menu->addMenu(QIcon::fromTheme(QStringLiteral("view-split-left-right")), i18nc("@title:menu side of the tabs", "Tab Position"));
    sidesMenu->setObjectName(QStringLiteral("tabPosition"));
    auto group = new QActionGroup(sidesMenu);
    const auto addSide = [this, sidesMenu, group](int side, const QString &text) {
        QAction *action = sidesMenu->addAction(text);
        action->setData(side);
        action->setCheckable(true);
        action->setChecked(WhaleAiCanvasSettings::tabPosition() == side);
        action->setEnabled(!WhaleAiCanvasSettings::self()->isTabPositionImmutable());
        group->addAction(action);
        connect(action, &QAction::triggered, this, [this, side] {
            WhaleAiCanvasSettings::setTabPosition(side);
            WhaleAiCanvasSettings::self()->save();
            readSettings();
            // The setting is for all windows.
            const QWidgetList windows = QApplication::topLevelWidgets();
            for (const QWidget *window : windows) {
                const auto panels = window->findChildren<WhaleAiCanvasPanel *>();
                for (WhaleAiCanvasPanel *panel : panels) {
                    if (panel != this) {
                        panel->readSettings();
                    }
                }
            }
        });
    };
    addSide(Side::Left, i18nc("@item:inmenu side of the tabs", "Left"));
    addSide(Side::Right, i18nc("@item:inmenu side of the tabs", "Right"));
    addSide(Side::Top, i18nc("@item:inmenu side of the tabs", "Top"));
    addSide(Side::Bottom, i18nc("@item:inmenu side of the tabs", "Bottom"));
}

void WhaleAiCanvasPanel::showTabMenu(const QPoint &position)
{
    const int index = m_tabs->tabBar()->tabAt(position);
    auto tab = qobject_cast<WhaleAiToolTab *>(m_tabs->widget(index));
    if (!tab) {
        return;
    }
    const QString id = tab->id();
    QMenu menu(this);
    const bool kept = m_store.pinned().contains(id);
    QAction *keep = menu.addAction(QIcon::fromTheme(QStringLiteral("window-pin")), i18nc("@action:inmenu", "Keep on Canvas"));
    keep->setCheckable(true);
    keep->setChecked(kept);
    connect(keep, &QAction::triggered, this, [this, id, kept] {
        if (kept) {
            unkeepTool(id);
        } else {
            keepTool(id);
        }
    });
    connect(menu.addAction(QIcon::fromTheme(QStringLiteral("view-refresh")), i18nc("@action:inmenu", "Reload")), &QAction::triggered, tab, [tab] {
        if (!tab->isBlocked()) {
            tab->load();
        }
    });
    connect(menu.addAction(QIcon::fromTheme(QStringLiteral("folder-open")), i18nc("@action:inmenu", "Show Folder")), &QAction::triggered, this, [this, tab] {
        Q_EMIT localUrlActivated(QUrl::fromLocalFile(tab->tool().folder));
    });
    menu.addSeparator();
    connect(menu.addAction(QIcon::fromTheme(QStringLiteral("tab-close")), i18nc("@action:inmenu", "Close")), &QAction::triggered, this, [this, id] {
        closeTool(id);
    });
    menu.exec(m_tabs->tabBar()->mapToGlobal(position));
}

bool WhaleAiCanvasPanel::urlChanged()
{
    return true;
}

void WhaleAiCanvasPanel::hideEvent(QHideEvent *event)
{
    // Nothing plays unseen.
    m_player->stop();
    Panel::hideEvent(event);
}

#include "moc_whaleaicanvaspanel.cpp"
