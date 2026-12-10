/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "whaleviewcontextimpl.h"

#include "dolphinviewbridge.h"
#include "whalefileoperationsimpl.h"
#include "whalepreviewproviderimpl.h"
#include "whaletreecache.h"
#include "whaletreescannerimpl.h"

WhaleViewContextImpl::WhaleViewContextImpl(DolphinViewBridge *bridge, QObject *parent)
    : Orcinus::ViewContext(parent)
    , m_bridge(bridge)
{
    connect(bridge, &DolphinViewBridge::urlChanged, this, &Orcinus::ViewContext::urlChanged);
    connect(bridge, &DolphinViewBridge::loadingStarted, this, &Orcinus::ViewContext::loadingStarted);
    connect(bridge, &DolphinViewBridge::loadingCompleted, this, &Orcinus::ViewContext::loadingCompleted);
    connect(bridge, &DolphinViewBridge::loadingCanceled, this, &Orcinus::ViewContext::loadingCanceled);
    connect(bridge, &DolphinViewBridge::selectionChanged, this, &WhaleViewContextImpl::slotSelectionChanged);
}

WhaleViewContextImpl::~WhaleViewContextImpl() = default;

QUrl WhaleViewContextImpl::url() const
{
    return m_bridge->url();
}

Orcinus::ItemList *WhaleViewContextImpl::items() const
{
    if (!m_items) {
        // A child of the context, so its connections to the model end with the context.
        m_items = m_bridge->createItemList(const_cast<WhaleViewContextImpl *>(this));
    }
    return m_items;
}

bool WhaleViewContextImpl::isLoading() const
{
    return m_bridge->isLoading();
}

Orcinus::Selection WhaleViewContextImpl::selection() const
{
    return m_bridge->selection();
}

void WhaleViewContextImpl::setSelection(const Orcinus::Selection &selection)
{
    const Orcinus::Selection before = m_bridge->selection();
    const Orcinus::Selection result = m_bridge->setSelection(selection);

    // The view shows what it asked for. Unless the result differs from that (URLs
    // outside the listing, an unknown current item), the bridge's report of this
    // change is not sent back to it; other contexts get it as usual.
    QList<QUrl> asked = selection.selected();
    QList<QUrl> applied = result.selected();
    std::sort(asked.begin(), asked.end());
    std::sort(applied.begin(), applied.end());
    asked.erase(std::unique(asked.begin(), asked.end()), asked.end());
    const bool asAsked = asked == applied && (selection.current().isEmpty() || selection.current() == result.current());
    if (asAsked && result != before) {
        m_ownSelection = result;
    } else {
        m_ownSelection.reset();
    }
}

void WhaleViewContextImpl::slotSelectionChanged(const Orcinus::Selection &selection)
{
    const bool echo = m_ownSelection && *m_ownSelection == selection;
    m_ownSelection.reset();
    if (!echo) {
        Q_EMIT selectionChanged(selection);
    }
}

void WhaleViewContextImpl::activateItems(const QList<QUrl> &urls)
{
    m_bridge->activateItems(urls);
}

void WhaleViewContextImpl::openFolder(const QUrl &url)
{
    m_bridge->openFolder(url);
}

void WhaleViewContextImpl::requestContextMenu(const QPoint &globalPos, const QUrl &url)
{
    m_bridge->requestContextMenu(globalPos, url);
}

void WhaleViewContextImpl::requestItemInfo(const QUrl &url)
{
    m_bridge->requestItemInfo(url);
}

Orcinus::PreviewProvider *WhaleViewContextImpl::previews() const
{
    if (!m_previews) {
        m_previews = new WhalePreviewProviderImpl(m_bridge, const_cast<WhaleViewContextImpl *>(this));
        m_previews->setViewSupportsPreviews(m_viewCapabilities & Orcinus::ViewCapability::Previews);
    }
    return m_previews;
}

Orcinus::FileOperations *WhaleViewContextImpl::fileOperations() const
{
    if (!m_fileOperations) {
        m_fileOperations = new WhaleFileOperationsImpl(m_bridge, const_cast<WhaleViewContextImpl *>(this));
    }
    return m_fileOperations;
}

Orcinus::TreeScanner *WhaleViewContextImpl::treeScanner() const
{
    if (!m_treeScanner) {
        m_treeScanner = new WhaleTreeScannerImpl(m_treeCache, const_cast<WhaleViewContextImpl *>(this));
    }
    return m_treeScanner;
}

void WhaleViewContextImpl::setTreeCache(WhaleTreeCache *cache)
{
    m_treeCache = cache;
}

void WhaleViewContextImpl::setViewCapabilities(Orcinus::ViewCapabilities capabilities)
{
    m_viewCapabilities = capabilities;
    if (m_previews) {
        m_previews->setViewSupportsPreviews(capabilities & Orcinus::ViewCapability::Previews);
    }
}

WhalePreviewProviderImpl *WhaleViewContextImpl::previewProviderIfCreated() const
{
    return m_previews;
}

#include "moc_whaleviewcontextimpl.cpp"
