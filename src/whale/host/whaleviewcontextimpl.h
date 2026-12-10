/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef WHALEVIEWCONTEXTIMPL_H
#define WHALEVIEWCONTEXTIMPL_H

#include "orcinus/viewcapabilities.h"
#include "orcinus/viewcontext.h"

#include <QPointer>

#include <optional>

class DolphinViewBridge;
class WhaleFileOperationsImpl;
class WhalePreviewProviderImpl;
class WhaleTreeCache;
class WhaleTreeScannerImpl;

/**
 * @brief The Orcinus::ViewContext of one view, backed by the DolphinView of its view area.
 *
 * All DolphinView state comes through the DolphinViewBridge, which must outlive the context.
 */
class WhaleViewContextImpl : public Orcinus::ViewContext
{
    Q_OBJECT

public:
    explicit WhaleViewContextImpl(DolphinViewBridge *bridge, QObject *parent = nullptr);
    ~WhaleViewContextImpl() override;

    QUrl url() const override;
    Orcinus::ItemList *items() const override;
    bool isLoading() const override;
    Orcinus::Selection selection() const override;
    void setSelection(const Orcinus::Selection &selection) override;
    void activateItems(const QList<QUrl> &urls) override;
    void openFolder(const QUrl &url) override;
    void requestContextMenu(const QPoint &globalPos, const QUrl &url) override;
    void requestItemInfo(const QUrl &url) override;
    Orcinus::PreviewProvider *previews() const override;
    Orcinus::FileOperations *fileOperations() const override;
    Orcinus::TreeScanner *treeScanner() const override;

    /**
     * Tells the context the capabilities of its view (set by the host after creating
     * the view and whenever they change): the previews follow Orcinus::ViewCapability::Previews.
     */
    void setViewCapabilities(Orcinus::ViewCapabilities capabilities);

    /**
     * Lets the context's tree scanner share the scans of @p cache (set by the host before
     * the view is created). Without it the scanner scans on its own.
     */
    void setTreeCache(WhaleTreeCache *cache);

    /**
     * @return The preview provider if the view has asked for it; for development tools.
     */
    WhalePreviewProviderImpl *previewProviderIfCreated() const;

private:
    void slotSelectionChanged(const Orcinus::Selection &selection);

    DolphinViewBridge *const m_bridge;
    // The selection this context's view has just set, so its echo is not sent back.
    std::optional<Orcinus::Selection> m_ownSelection;
    mutable Orcinus::ItemList *m_items = nullptr;
    mutable WhalePreviewProviderImpl *m_previews = nullptr;
    mutable WhaleFileOperationsImpl *m_fileOperations = nullptr;
    mutable WhaleTreeScannerImpl *m_treeScanner = nullptr;
    QPointer<WhaleTreeCache> m_treeCache;
    Orcinus::ViewCapabilities m_viewCapabilities;
};

#endif
