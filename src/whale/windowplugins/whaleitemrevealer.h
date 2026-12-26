/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef WHALEITEMREVEALER_H
#define WHALEITEMREVEALER_H

#include <QList>
#include <QObject>
#include <QSet>
#include <QUrl>

class DolphinView;
class KFileItemModel;

/**
 * @brief Selects items of a DolphinView that may be in folders which are not expanded yet (#41).
 *
 * It expands the folders down to the items and selects them once they are listed. It knows which
 * folders it has expanded, so it can collapse them again and leave alone those of the user.
 */
class WhaleItemRevealer : public QObject
{
    Q_OBJECT

public:
    /// @return The revealer of @p view, created when it is needed first.
    static WhaleItemRevealer *of(DolphinView *view);

    /// @return Whether folders can be expanded in the current view mode of @p view.
    static bool canExpand(const DolphinView *view);

    /**
     * Selects @p urls; the first one becomes the current item. Items that are not there, e.g.
     * hidden files, are left out; without any, the selection stays as it is. If the user selects
     * something else or goes to another folder in the meantime, nothing is selected. While the
     * view is still listing, e.g. just after a change of its folder, it waits for the listing.
     * @param collapse Collapse the folders expanded by earlier calls, unless they lead to @p urls
     *                 or the user has expanded a folder in them.
     */
    void reveal(const QList<QUrl> &urls, bool collapse);

private:
    explicit WhaleItemRevealer(DolphinView *view);

    /// @return Whether a folder was expanded whose items have to be waited for.
    bool expandNext();
    void advance();
    void finish();
    void collapseUnneeded();
    /// The folders between the location and @p url, from the top.
    QList<QUrl> foldersTo(const QUrl &url) const;
    void forgetCollapsed();

    DolphinView *const m_view;
    KFileItemModel *const m_model;
    QList<QUrl> m_targets; ///< empty when nothing is to be done
    QList<QUrl> m_selectedBefore;
    bool m_collapse = false;
    bool m_advancing = false;
    bool m_listing = false; ///< reveal() has waited for the listing of the view's folder
    QSet<QUrl> m_expanded; ///< by the revealer, and still expanded
};

#endif
