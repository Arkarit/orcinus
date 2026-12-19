/*
 * SPDX-FileCopyrightText: 2010 Peter Penz <peter.penz19@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "dolphindockwidget.h"

#include <KLocalizedString>

#include <QActionGroup>
#include <QContextMenuEvent>
#include <QEvent>
#include <QMainWindow>
#include <QMenu>
#include <QStyle>

#include <array>
#include <tuple>

namespace
{
// Without the 'Floatable' feature: a panel must not become a window by accident while it is
// dragged to another side. See also https://bugs.kde.org/show_bug.cgi?id=322299
// Orcinus: detach() does it on purpose.
const QDockWidget::DockWidgetFeatures DefaultDockWidgetFeatures = QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetClosable;

// Orcinus: the button of 'Floatable' docks the panel again.
const QDockWidget::DockWidgetFeatures DetachedDockWidgetFeatures = DefaultDockWidgetFeatures | QDockWidget::DockWidgetFloatable;
}

// Empty titlebar for the dock widgets when "Lock Layout" has been activated.
class DolphinDockTitleBar : public QWidget
{
    Q_OBJECT

public:
    explicit DolphinDockTitleBar(QWidget *parent = nullptr)
        : QWidget(parent)
    {
    }
    ~DolphinDockTitleBar() override = default;

    QSize minimumSizeHint() const override
    {
        return QSize(0, 0);
    }

    QSize sizeHint() const override
    {
        return minimumSizeHint();
    }
};

DolphinDockWidget::DolphinDockWidget(const QString &title, QWidget *parent, Qt::WindowFlags flags)
    : QDockWidget(title, parent, flags)
    , m_locked(false)
    , m_dockTitleBar(nullptr)
{
    setFeatures(DefaultDockWidgetFeatures);

    // Orcinus: also when the saved window state or the button in the title bar changes it. Later,
    // because QDockWidget is in the middle of the change.
    connect(
        this,
        &QDockWidget::topLevelChanged,
        this,
        [this] {
            updateTitleBar(isDetached());
        },
        Qt::QueuedConnection);
}

DolphinDockWidget::~DolphinDockWidget() = default;

void DolphinDockWidget::setLocked(bool lock)
{
    if (lock != m_locked) {
        m_locked = lock;
        updateTitleBar(isDetached());
    }
}

bool DolphinDockWidget::isDetached() const
{
    // Before it is added to the main window, a panel is a window as well.
    return isFloating() && parentWidget();
}

void DolphinDockWidget::updateTitleBar(bool detached)
{
    // A detached panel keeps its title bar when the panels are locked, otherwise it could neither be
    // moved nor closed (https://bugs.kde.org/show_bug.cgi?id=288629).
    const bool hidden = m_locked && !detached;
    if (hidden && !m_dockTitleBar) {
        m_dockTitleBar = new DolphinDockTitleBar(this);
    }
    if (titleBarWidget() != (hidden ? m_dockTitleBar : nullptr)) {
        setTitleBarWidget(hidden ? m_dockTitleBar : nullptr);
    }
    setFeatures(detached ? DetachedDockWidgetFeatures : m_locked ? QDockWidget::DockWidgetClosable : DefaultDockWidgetFeatures);
}

void DolphinDockWidget::dockAt(Qt::DockWidgetArea area)
{
    auto *mainWindow = qobject_cast<QMainWindow *>(parentWidget());
    if (!mainWindow || !isAreaAllowed(area) || (!isFloating() && mainWindow->dockWidgetArea(this) == area)) {
        return;
    }
    const bool wasHidden = isHidden();
    const bool keepWidth = !wasHidden && (area == Qt::LeftDockWidgetArea || area == Qt::RightDockWidgetArea)
        && (isFloating() || mainWindow->dockWidgetArea(this) != Qt::BottomDockWidgetArea);
    const int oldWidth = width();
    // First the side, then the state: otherwise it would dock at its old side.
    mainWindow->addDockWidget(area, this);
    setFloating(false);
    updateTitleBar(false);
    setVisible(!wasHidden);
    if (keepWidth) {
        mainWindow->resizeDocks({this}, {oldWidth}, Qt::Horizontal);
    }
}

void DolphinDockWidget::detach()
{
    if (isFloating()) {
        return;
    }
    const QSize oldSize = size();
    // The title bar first: it is part of how the window is created.
    updateTitleBar(true);
    setFloating(true);
    if (!m_wasDetached) {
        m_wasDetached = true; // from now on QDockWidget remembers the size
        resize(oldSize.expandedTo(QSize(240, 240)));
    }
}

void DolphinDockWidget::addPositionActions(QMenu *menu)
{
    const auto *mainWindow = qobject_cast<QMainWindow *>(parentWidget());
    if (!mainWindow) {
        return;
    }
    auto *group = new QActionGroup(menu);
    const auto add = [menu, group](const QString &objectName, const QString &text, bool current) {
        QAction *action = menu->addAction(text);
        action->setObjectName(objectName);
        action->setCheckable(true);
        action->setChecked(current);
        group->addAction(action);
        return action;
    };
    const std::array<std::tuple<Qt::DockWidgetArea, QString, QString>, 3> sides{{
        {Qt::LeftDockWidgetArea, QStringLiteral("position_left"), i18nc("@option:radio position of a panel", "Left")},
        {Qt::RightDockWidgetArea, QStringLiteral("position_right"), i18nc("@option:radio position of a panel", "Right")},
        {Qt::BottomDockWidgetArea, QStringLiteral("position_bottom"), i18nc("@option:radio position of a panel", "Bottom")},
    }};
    for (const auto &[area, objectName, text] : sides) {
        if (isAreaAllowed(area)) {
            connect(add(objectName, text, !isFloating() && mainWindow->dockWidgetArea(this) == area), &QAction::triggered, this, [this, area = area] {
                dockAt(area);
            });
        }
    }
    connect(add(QStringLiteral("position_detached"), i18nc("@option:radio position of a panel: a window of its own", "Detached"), isFloating()),
            &QAction::triggered,
            this,
            &DolphinDockWidget::detach);
}

QAction *DolphinDockWidget::positionAction()
{
    if (!m_positionMenu) {
        m_positionMenu = new QMenu(i18nc("@title:menu where a panel is in the window", "Position Panel"), this);
        m_positionMenu->setIcon(QIcon::fromTheme(QStringLiteral("view-split-left-right")));
        connect(m_positionMenu, &QMenu::aboutToShow, this, [this] {
            qDeleteAll(m_positionMenu->findChildren<QActionGroup *>());
            m_positionMenu->clear();
            addPositionActions(m_positionMenu);
        });
    }
    return m_positionMenu->menuAction();
}

QAction *DolphinDockWidget::configureAction()
{
    if (!m_configureAction) {
        m_configureAction =
            new QAction(QIcon::fromTheme(QStringLiteral("configure")), i18nc("@action:inmenu opens the settings of a panel", "Configure Panel…"), this);
        m_configureAction->setObjectName(QStringLiteral("configure_panel"));
        connect(m_configureAction, &QAction::triggered, this, &DolphinDockWidget::configureRequested);
    }
    return m_configureAction;
}

void DolphinDockWidget::setContentsMenuEnabled(bool enabled)
{
    m_contentsMenuEnabled = enabled;
}

void DolphinDockWidget::setDefaultArea(Qt::DockWidgetArea area)
{
    m_defaultArea = area;
}

Qt::DockWidgetArea DolphinDockWidget::defaultArea() const
{
    return m_defaultArea;
}

void DolphinDockWidget::contextMenuEvent(QContextMenuEvent *event)
{
    // Contents with a menu of their own may still let the event through after showing it.
    const bool onContents = widget() && widget()->geometry().contains(event->pos());
    if (onContents ? !m_contentsMenuEnabled : !isFloating()) {
        QDockWidget::contextMenuEvent(event);
        return;
    }
    QMenu menu(this);
    addPositionActions(&menu);
    menu.addSeparator();
    menu.addAction(configureAction());
    menu.addSeparator();
    connect(menu.addAction(QIcon::fromTheme(QStringLiteral("window-close")), i18nc("@action:inmenu", "Close Panel")),
            &QAction::triggered,
            this,
            &QWidget::close);
    menu.exec(event->globalPos());
}

bool DolphinDockWidget::isLocked() const
{
    return m_locked;
}

bool DolphinDockWidget::event(QEvent *event)
{
    switch (event->type()) {
    case QEvent::Show:
    case QEvent::Hide:
        if (event->spontaneous()) {
            // The Dolphin window has been minimized or restored. We do not want this to be interpreted like a user was toggling the visibility of this widget.
            // We return here so no QDockWidget::visibilityChanged() signal is emitted. This does not seem to happen either way on Wayland.
            return true;
        }
        [[fallthrough]];
    default:
        return QDockWidget::event(event);
    }
}

#include "dolphindockwidget.moc"
#include "moc_dolphindockwidget.cpp"
