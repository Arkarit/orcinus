/*
 * SPDX-FileCopyrightText: 2010 Peter Penz <peter.penz19@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef DOLPHIN_DOCK_WIDGET_H
#define DOLPHIN_DOCK_WIDGET_H

#include <QDockWidget>

class QMenu;

/**
 * @brief Extends QDockWidget to be able to get locked.
 */
class DolphinDockWidget : public QDockWidget
{
    Q_OBJECT

public:
    explicit DolphinDockWidget(const QString &title = QString(), QWidget *parent = nullptr, Qt::WindowFlags flags = {});
    ~DolphinDockWidget() override;

    /**
     * @param lock If \a lock is true, the title bar of the dock-widget will get hidden so
     *             that it is not possible for the user anymore to move or undock the dock-widget.
     */
    void setLocked(bool lock);
    bool isLocked() const;

    /**
     * Docks the panel at the side @p area of its main window, also when it was detached. Unlike
     * dragging it, this works with locked panels as well.
     */
    void dockAt(Qt::DockWidgetArea area);

    /**
     * Makes the panel a window of its own. It still belongs to the main window: it is hidden and
     * closed with it. Detaching is only possible this way, not by dragging the panel.
     */
    void detach();

    /**
     * Adds the positions the panel can have, as radio buttons: the sides where it is allowed, and
     * "Detached".
     */
    void addPositionActions(QMenu *menu);

    /**
     * @return The menu "Position Panel" for the context menu of the panel.
     */
    QAction *positionAction();

    /**
     * @return "Configure Panel…" for the context menu of the panel; it emits configureRequested().
     */
    QAction *configureAction();

    /**
     * For panels whose contents have no context menu: right-clicking them opens the menu with the
     * position and the settings of the panel.
     */
    void setContentsMenuEnabled(bool enabled);

    /**
     * The side where the panel is for new users; Qt::NoDockWidgetArea if it is not set.
     */
    void setDefaultArea(Qt::DockWidgetArea area);
    Qt::DockWidgetArea defaultArea() const;

Q_SIGNALS:
    /** The user wants to see the settings of this panel. */
    void configureRequested();

protected:
    /**
     * Make sure we do not emit QDockWidget::visibilityChanged() signals whenever Dolphin's window is minimized or restored.
     */
    bool event(QEvent *event) override;

    /**
     * The menu of a detached panel, and of contents without a menu of their own. The title bar of a
     * docked panel leaves the menu to the main window.
     */
    void contextMenuEvent(QContextMenuEvent *event) override;

private:
    bool isDetached() const;
    /** A title bar and the features for being docked or detached, locked or not. */
    void updateTitleBar(bool detached);

    bool m_locked;
    bool m_wasDetached = false;
    bool m_contentsMenuEnabled = false;
    Qt::DockWidgetArea m_defaultArea = Qt::NoDockWidgetArea;
    QMenu *m_positionMenu = nullptr;
    QAction *m_configureAction = nullptr;
    QWidget *m_dockTitleBar;
};

#endif
