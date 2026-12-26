/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "whaleitemrevealer.h"

#include "dolphin_compactmodesettings.h"
#include "dolphin_detailsmodesettings.h"
#include "kitemviews/kfileitemmodel.h"
#include "kitemviews/kitemlistcontainer.h"
#include "kitemviews/kitemlistcontroller.h"
#include "kitemviews/kitemlistselectionmanager.h"
#include "kitemviews/kitemlistview.h"
#include "views/dolphinview.h"

#include <KFileItem>

#include <algorithm>
#include <utility>

namespace
{
QUrl parentOf(const QUrl &url)
{
    return url.adjusted(QUrl::StripTrailingSlash).adjusted(QUrl::RemoveFilename | QUrl::StripTrailingSlash);
}
}

WhaleItemRevealer::WhaleItemRevealer(DolphinView *view)
    : QObject(view)
    , m_view(view)
    , m_model(qobject_cast<KFileItemModel *>(view->itemListContainer()->controller()->model()))
{
    connect(m_model, &KFileItemModel::directoryLoadingCompleted, this, &WhaleItemRevealer::advance);
    connect(m_model, &KFileItemModel::itemsRemoved, this, &WhaleItemRevealer::forgetCollapsed);
    connect(view, &DolphinView::urlChanged, this, [this]() {
        m_listing = false;
        m_targets.clear();
        m_expanded.clear();
    });
}

WhaleItemRevealer *WhaleItemRevealer::of(DolphinView *view)
{
    auto *revealer = view->findChild<WhaleItemRevealer *>(QString(), Qt::FindDirectChildrenOnly);
    return revealer ? revealer : new WhaleItemRevealer(view);
}

bool WhaleItemRevealer::canExpand(const DolphinView *view)
{
    return (view->viewMode() == DolphinView::DetailsView && DetailsModeSettings::expandableFolders())
        || (view->viewMode() == DolphinView::CompactView && CompactModeSettings::expandableFolders());
}

void WhaleItemRevealer::reveal(const QList<QUrl> &urls, bool collapse)
{
    m_targets = urls;
    m_collapse = collapse;
    m_listing = false;
    m_selectedBefore = m_view->selectedItems().urlList();
    if (m_targets.isEmpty()) {
        return;
    }
    if (m_model->isLoading()) {
        // E.g. the view has just gone to another folder: advance() goes on once it is listed.
        m_listing = true;
        return;
    }
    if (!expandNext()) {
        finish();
    }
}

QList<QUrl> WhaleItemRevealer::foldersTo(const QUrl &url) const
{
    const QUrl location = m_view->url().adjusted(QUrl::StripTrailingSlash);
    QList<QUrl> folders;
    for (QUrl folder = parentOf(url); location.isParentOf(folder); folder = parentOf(folder)) {
        folders.prepend(folder);
    }
    return folders;
}

bool WhaleItemRevealer::expandNext()
{
    if (!canExpand(m_view)) {
        return false;
    }
    // Expanding a cached folder may complete at once.
    m_advancing = true;
    bool waiting = false;
    const QList<QUrl> targets = m_targets;
    for (const QUrl &target : targets) {
        const QList<QUrl> folders = foldersTo(target);
        for (const QUrl &folder : folders) {
            const int index = m_model->index(folder);
            if (index < 0) {
                break; // its parent is being listed, or it is not shown
            }
            if (!m_model->isExpanded(index)) {
                if (m_model->setExpanded(index, true)) {
                    m_expanded.insert(folder);
                    waiting = true;
                }
            }
        }
    }
    m_advancing = false;
    return waiting;
}

void WhaleItemRevealer::advance()
{
    if (m_targets.isEmpty()) {
        return;
    }
    if (m_advancing) {
        // In the middle of expandNext(): look again after it.
        QMetaObject::invokeMethod(this, &WhaleItemRevealer::advance, Qt::QueuedConnection);
        return;
    }
    if (!expandNext()) {
        finish();
    }
}

void WhaleItemRevealer::finish()
{
    const QList<QUrl> targets = std::exchange(m_targets, {});
    const QList<QUrl> selected = m_view->selectedItems().urlList();
    // After a change of the folder, the view selects the folder it came from by itself, later on;
    // that is not the user's choice.
    if (!std::exchange(m_listing, false) && QSet<QUrl>(selected.cbegin(), selected.cend()) != QSet<QUrl>(m_selectedBefore.cbegin(), m_selectedBefore.cend())) {
        return; // the user was faster
    }

    KItemSet items;
    int current = -1;
    QUrl currentUrl;
    for (const QUrl &url : targets) {
        const int index = m_model->index(url);
        if (index >= 0) {
            items.insert(index);
            if (current < 0) {
                current = index;
                currentUrl = url;
            }
        }
    }
    if (current >= 0) {
        // As a click does it, so that linked views follow.
        KItemListSelectionManager *manager = m_view->itemListContainer()->controller()->selectionManager();
        manager->endAnchoredSelection();
        manager->setCurrentItem(current);
        manager->setSelectedItems(items);
        manager->beginAnchoredSelection(current);
    }
    if (m_collapse) {
        m_targets = targets;
        collapseUnneeded();
        m_targets.clear();
    }
    if (const int index = m_model->index(currentUrl); current >= 0 && index >= 0) {
        m_view->itemListContainer()->controller()->view()->scrollToItem(index);
    }
}

void WhaleItemRevealer::collapseUnneeded()
{
    QSet<QUrl> needed;
    for (const QUrl &target : std::as_const(m_targets)) {
        const QList<QUrl> folders = foldersTo(target);
        needed.unite(QSet<QUrl>(folders.cbegin(), folders.cend()));
    }
    QList<QUrl> unneeded = (m_expanded - needed).values();
    // The inner ones first: a folder is not to open them again when the user expands it.
    std::sort(unneeded.begin(), unneeded.end(), [](const QUrl &a, const QUrl &b) {
        return a.path().size() > b.path().size();
    });
    for (const QUrl &folder : std::as_const(unneeded)) {
        const QSet<QUrl> expanded = m_model->expandedDirectories();
        const bool inUse = std::any_of(expanded.cbegin(), expanded.cend(), [&folder](const QUrl &other) {
            return folder.isParentOf(other);
        });
        if (inUse) {
            continue; // the user has expanded a folder in it
        }
        if (const int index = m_model->index(folder); index >= 0) {
            m_model->setExpanded(index, false);
        }
        m_expanded.remove(folder);
    }
}

void WhaleItemRevealer::forgetCollapsed()
{
    // Expanded again after that, it is a folder of the user.
    m_expanded.removeIf([this](const QUrl &folder) {
        return !m_model->isExpanded(m_model->index(folder));
    });
}

#include "moc_whaleitemrevealer.cpp"
