/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "whalewindowcontextimpl.h"

#include "dolphinmainwindow.h"
#include "dolphintabpage.h"
#include "dolphintabwidget.h"
#include "dolphinviewcontainer.h"
#include "global.h"
#include "views/dolphinview.h"

#include <KFileItem>

WhaleWindowContextImpl::WhaleWindowContextImpl(DolphinMainWindow *window)
    : Orcinus::WindowContext(window)
    , m_window(window)
{
    // The main window emits both when the active view changed as well.
    connect(window, &DolphinMainWindow::urlChanged, this, &WhaleWindowContextImpl::urlChanged);
    connect(window, &DolphinMainWindow::selectionChanged, this, [this](const KFileItemList &selection) {
        Q_EMIT selectionChanged(selection.urlList());
    });
}

WhaleWindowContextImpl::~WhaleWindowContextImpl() = default;

QUrl WhaleWindowContextImpl::url() const
{
    const DolphinViewContainer *container = m_window->activeViewContainer();
    return container ? container->url() : QUrl();
}

QList<QUrl> WhaleWindowContextImpl::selectedItems() const
{
    const DolphinViewContainer *container = m_window->activeViewContainer();
    return container ? container->view()->selectedItems().urlList() : QList<QUrl>();
}

void WhaleWindowContextImpl::openUrl(const QUrl &url, OpenTarget target)
{
    switch (target) {
    case OpenTarget::ActiveView:
        m_window->changeUrl(url);
        break;
    case OpenTarget::NewTab:
        m_window->openNewTabAndActivate(url);
        break;
    case OpenTarget::OtherView: {
        DolphinTabPage *tabPage = m_window->m_tabWidget->currentTabPage();
        if (!tabPage->splitViewEnabled()) {
            // The new half would become the active view; the active view stays the same.
            DolphinViewContainer *active = tabPage->activeViewContainer();
            tabPage->setSplitViewEnabled(true, WithAnimation, url);
            active->setActive(true);
        } else {
            tabPage->inactiveViewContainer()->setUrl(url);
        }
        break;
    }
    }
}

void WhaleWindowContextImpl::selectItems(const QList<QUrl> &urls)
{
    if (DolphinViewContainer *container = m_window->activeViewContainer()) {
        container->view()->selectUrls(urls);
    }
}

void WhaleWindowContextImpl::refreshItemStates()
{
    const QVector<DolphinViewContainer *> containers = m_window->viewContainers();
    for (DolphinViewContainer *container : containers) {
        container->view()->refreshVersionControlStates();
    }
}

QWidget *WhaleWindowContextImpl::window() const
{
    return m_window;
}

#include "moc_whalewindowcontextimpl.cpp"
