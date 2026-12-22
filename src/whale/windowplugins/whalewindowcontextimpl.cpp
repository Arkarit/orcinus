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
#include "orcinus/selection.h"
#include "orcinus/view.h"
#include "views/dolphinview.h"
#include "whaleaipanel.h"
#include "whaleitemrevealer.h"
#include "whaleviewhost.h"

#include <KActionCollection>
#include <KFileItem>

#include <QAction>

#include <algorithm>
#include <iterator>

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

void WhaleWindowContextImpl::revealItems(const QList<QUrl> &urls, Reveal mode)
{
    DolphinViewContainer *container = m_window->activeViewContainer();
    if (!container || urls.isEmpty()) {
        return;
    }
    DolphinView *view = container->view();
    const QUrl location = container->url().adjusted(QUrl::StripTrailingSlash);
    const auto isBelow = [&location](const QUrl &url) {
        return location.isParentOf(url);
    };

    WhaleViewHost *host = container->viewHost();
    if (host && !host->isDolphinViewShown()) {
        // A view that shows more than the folder (the treemap) shows the items where they are.
        constexpr auto needed = Orcinus::ViewCapability::RecursiveContent | Orcinus::ViewCapability::LinkedSelection;
        if ((host->currentView()->capabilities() & needed) == needed && isBelow(urls.first())) {
            host->showLinkedSelection(Orcinus::Selection(urls, urls.first()));
            return;
        }
    } else if (isBelow(urls.first()) && (WhaleItemRevealer::canExpand(view) || (host && host->isRecursiveContentShown()))) {
        QList<QUrl> below;
        std::copy_if(urls.cbegin(), urls.cend(), std::back_inserter(below), isBelow);
        WhaleItemRevealer::of(view)->reveal(below, mode == Reveal::ExpandAndCollapse);
        return;
    }

    const auto folderOf = [](const QUrl &url) {
        return url.adjusted(QUrl::StripTrailingSlash).adjusted(QUrl::RemoveFilename | QUrl::StripTrailingSlash);
    };
    const QUrl folder = folderOf(urls.first());
    QList<QUrl> inFolder;
    std::copy_if(urls.cbegin(), urls.cend(), std::back_inserter(inFolder), [&](const QUrl &url) {
        return folderOf(url) == folder;
    });
    if (folder != location) {
        openUrl(folder);
    }
    selectItems(inFolder);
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

bool WhaleWindowContextImpl::isAiAvailable() const
{
    return m_window->findChild<WhaleAiPanel *>() != nullptr;
}

void WhaleWindowContextImpl::askAi(const QString &prompt)
{
    WhaleAiPanel *panel = m_window->findChild<WhaleAiPanel *>();
    if (!panel || prompt.trimmed().isEmpty()) {
        return;
    }
    // Shown as the user would show it, so the window remembers it.
    if (QWidget *dock = panel->parentWidget(); dock && !dock->isVisible()) {
        if (QAction *show = m_window->actionCollection()->action(QStringLiteral("show_ai_panel"))) {
            show->trigger();
        } else {
            dock->show();
        }
    }
    if (QWidget *dock = panel->parentWidget()) {
        dock->raise();
    }
    panel->addToInput(prompt);
}

#include "moc_whalewindowcontextimpl.cpp"
