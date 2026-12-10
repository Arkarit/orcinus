/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef WHALEVIEWHOST_H
#define WHALEVIEWHOST_H

#include "orcinus/selection.h"
#include "whalecontentscope.h"
#include "whaleviewstate.h"

#include <QList>
#include <QPointer>
#include <QWidget>

#include <memory>

class DolphinView;
class DolphinViewAdapter;
class DolphinViewBridge;
class QMimeData;
class QStackedLayout;
namespace Orcinus
{
class View;
}
class WhaleViewContextImpl;
namespace Orcinus
{
class ViewPlugin;
}
class WhaleRecursiveContent;
class WhaleViewRegistry;

/**
 * @brief Shows the active view of one view area (DolphinViewContainer).
 *
 * The host takes the place of the DolphinView in the container's layout. It shows
 * either the DolphinView itself (through a DolphinViewAdapter) or the view of a
 * plugin. The DolphinView is never destroyed: while a plugin view is shown it stays
 * hidden, so the shell keeps working with it unchanged.
 *
 * While a plugin view is shown the host is the focus boundary of the view area:
 * - The interactive child widgets of the DolphinView are disabled, so neither
 *   internal setFocus() calls nor an inline editor can move the focus into the
 *   hidden view.
 * - The focus proxy of the DolphinView points to the plugin widget, so the shell's
 *   view()->setFocus() calls reach the visible view.
 * - Focus entering the plugin widget is reported by activationRequested(), which
 *   the container turns into the activation of its view area (split view).
 *
 * Content scope (F1): the file list shows the location's items or the files below it
 * (WhaleRecursiveContent). The scope belongs to the file list: it is its state in the
 * history and the session, the user's choice is remembered per location apart from the
 * preferred view (WhaleViewPreferences), and it only takes effect while the file list is
 * shown at a local folder. Plugin views always see the location's own items.
 */
class WhaleViewHost : public QWidget
{
    Q_OBJECT

public:
    /**
     * @return The ID of the built-in file list view.
     */
    static QString dolphinViewId();

    WhaleViewHost(DolphinView *dolphinView, QWidget *parent);
    ~WhaleViewHost() override;

    /**
     * @return dolphinViewId() or the plugin ID of the shown view.
     */
    QString currentViewId() const;

    /**
     * @return The shown view: the DolphinViewAdapter or a plugin view.
     */
    Orcinus::View *currentView() const;

    bool isDolphinViewShown() const;

    /**
     * LK: @return The selection of the shown view, for the other view of a linked split
     *         view: the selection of the view area, or the view's own (selectedItems())
     *         of a plugin view that shows more than the listing, which may be deeper.
     */
    Orcinus::Selection linkedSelection() const;

    /**
     * LK: shows the selection of the other view of a linked split view in the shown view
     *     (DolphinView::showLinkedSelection(), Orcinus::View::showLinkedSelection()).
     */
    void showLinkedSelection(const Orcinus::Selection &selection);

    /**
     * Shows the DolphinView and destroys the plugin view, if any.
     */
    void showDolphinView();

    /**
     * The container replaced its DolphinView by @p dolphinView (upstream's swapView(), e.g. for
     * the columns view): the host shows the new one in its place and follows it from now on. A
     * plugin view is closed first. The old view is only taken out; the container deletes it.
     */
    void replaceDolphinView(DolphinView *dolphinView);

    /**
     * The user chose the view @p viewId (dolphinViewId() or a plugin ID) for the current
     * location, e.g. in the view switcher: shows it and, if it could be shown, remembers it
     * as the view of the location (WhaleViewPreferences). Automatic changes of the view
     * (history, session, fallbacks, preferences) never go through here.
     * @return False if the view could not be shown; nothing is remembered then.
     */
    bool selectView(const QString &viewId);

    /**
     * Shows a new view created by @p plugin instead of the current view.
     * @return False if the plugin does not support the location (Orcinus::ViewPlugin::
     *         supportsUrl()) or did not provide a view with a widget; the current view
     *         stays in that case.
     */
    bool showPluginView(const QString &pluginId, Orcinus::ViewPlugin *plugin);

    /**
     * History (called by DolphinViewContainer around its own location state):
     * @return Dolphin's @p dolphinState of the location being left, wrapped together
     *         with the shown view and the states of the views (WhalePersistence).
     */
    QByteArray wrapLocationState(const QByteArray &dolphinState);

    /**
     * History: the location has changed. Shows the view stored in @p locationState and
     * hands it its state; the history has priority over the preferred view of the location.
     * Without Whale data (a new location, or an entry of an older Whale/Dolphin) the view
     * preferred at the location is shown (WhaleViewPreferences); without a preference the
     * shown view stays. A plugin view that does not support the new location is replaced by
     * the file list.
     * @return Dolphin's part of @p locationState for DolphinView::restoreState().
     */
    QByteArray unwrapLocationState(const QByteArray &locationState);

    /**
     * Session: @return the session data of the view areas @p hosts of one tab.
     */
    static QByteArray saveSessionState(const QList<WhaleViewHost *> &hosts);

    /**
     * Session: shows the views stored in @p data in the view areas @p hosts of one tab.
     * Missing, damaged or older data without Whale's part leaves the views as they are.
     */
    static void restoreSessionState(const QList<WhaleViewHost *> &hosts, const QByteArray &data);

    /**
     * @return The shown view and the states of the views at the current location.
     */
    WhaleViewsState viewsState() const;

    /**
     * How the last history or session restore went; for tests and development tools.
     */
    struct RestoreInfo {
        /// "history" or "session", "preference" for the preferred view of a new location
        /// (O3), or "location" when a view could not show a new location; empty if nothing
        /// was restored yet
        QString source;
        QString requestedViewId;
        QString shownViewId;
        bool fallback = false; ///< the requested view could not be shown
    };
    RestoreInfo lastRestore() const;

    /**
     * What decided about the shown view: "user" (selectView()), "preference", "history",
     * "session", "fallback" (the requested view could not be shown), "kept" (a new location
     * without a preference: the view stayed), or "initial" (nothing decided yet). For tests
     * and development tools.
     */
    QString viewOrigin() const;

    /**
     * F1: @return The content scope of the file list at the current location, as the user
     *         (or the history, the session, the location's preference) chose it.
     */
    WhaleContentScope contentScope() const;

    /**
     * F1: the user chose @p scope for the file list at the current location ("Include
     * Subfolders"): it is applied and remembered for the location (WhaleViewPreferences).
     * The shown view, the location and the view mode stay.
     */
    void selectContentScope(WhaleContentScope scope);

    /**
     * F1: @return True if the file list could show the files below the location: it is
     *         shown, and the location is a local folder.
     */
    bool supportsRecursiveContent() const;

    /**
     * The options of the View menu that change what the shown view displays.
     */
    enum class ViewOption {
        FlatContent, ///< "Show flat (no folders)": the content scope of the file list (F1)
        Previews, ///< "Show Previews"
        HiddenFiles, ///< "Show Hidden Files"
    };

    /**
     * @return True if the shown view honors @p option at the current location: the
     *         capabilities of the shown view (the file list has all of them), and for
     *         FlatContent supportsRecursiveContent(). The option's setting is kept either way.
     */
    bool supportsViewOption(ViewOption option) const;

    /**
     * F1: @return True if the file list shows the files below the location now.
     */
    bool isRecursiveContentShown() const;

    /**
     * F1: what decided about the content scope: "user", "preference", "default" (a new
     * location without a preference), "history", "session" or "initial".
     */
    QString contentScopeOrigin() const;

    /**
     * F1: the recursive content of the file list, for Whale's actions and development tools.
     */
    WhaleRecursiveContent *recursiveContent() const;

    /**
     * @return False while the shown view has no single destination folder for new items,
     *         because it shows items from many folders: the file list showing the files below
     *         the location (F1), or a plugin view with the RecursiveContent capability.
     *         Creating, pasting, duplicating and dropping are refused then; removing items
     *         and moving them away (Cut) still work.
     */
    bool hasDestination() const;

    /**
     * What would create new items in the view area.
     */
    enum class Refusal {
        Paste, ///< Paste
        Drop, ///< a drop
        Create, ///< Create New, New Folder, Duplicate
        Transfer, ///< copying or moving items here from the other half of a split view
    };

    /**
     * @return The explanation for refusing @p kind, or an empty string if the view area
     *         has a destination (hasDestination()).
     */
    QString refusal(Refusal kind) const;

    /**
     * @return True if @p kind is refused (hasDestination() is false); the user is told why
     *         in the view area's message area.
     */
    bool refuse(Refusal kind);

    /**
     * Tells the host whether its view area is the active one. On activation a shown
     * plugin view gets the focus, just as DolphinView::setActive() focuses itself.
     */
    void setActive(bool active);

    /**
     * @return The bridge to the DolphinView of this view area. For Whale's own
     *         development tools; views use their Orcinus::ViewContext.
     */
    DolphinViewBridge *bridge() const;

    /**
     * @return The DolphinView of this view area (shown or hidden), e.g. to route Whale's
     *         actions (WhaleCommandRouter).
     */
    DolphinView *dolphinView() const;

    /**
     * @return The context of the shown plugin view, or null while the DolphinView is
     *         shown. For Whale's own development tools.
     */
    WhaleViewContextImpl *pluginContext() const;

Q_SIGNALS:
    void currentViewChanged(const QString &viewId);

    /**
     * Is emitted when the shown view reports changed capabilities.
     */
    void capabilitiesChanged();

    /**
     * Is emitted when the focus enters a shown plugin view.
     */
    void activationRequested();

    /**
     * Is emitted when the shown plugin view reports another selection of its own
     * (Orcinus::View::selectedItemsChanged()).
     */
    void viewSelectionChanged();

    /**
     * F1: the content scope, or whether it takes effect, changed.
     */
    void contentScopeChanged();

    /**
     * @p message should be shown in the view area's message area, e.g. why a drop or
     * Paste was refused.
     */
    void messageRequested(const QString &message);

protected:
    void showEvent(QShowEvent *event) override;
    // Drops into a plugin view without a destination (its widgets do not accept drops).
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragMoveEvent(QDragMoveEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private:
    void applyPreferredView();
    WhaleViewRegistry *registry() const;
    void applyViewsState(const WhaleViewsState &views, const QString &source);
    void keepPluginState();
    void notifyWindow();
    void destroyPluginView();
    void silenceDolphinView();
    void restoreDolphinView();
    void slotFocusChanged(QWidget *old, QWidget *now);
    void checkUrlSupported();
    void applyPreferredContentScope();
    void setContentScope(WhaleContentScope scope, const QString &origin);
    void updateRecursiveContent();
    QByteArray fileListState() const;
    void updateDestinationGuards();
    void refuseDrag(QDropEvent *event);

    DolphinView *m_dolphinView;
    QStackedLayout *m_stack;
    bool m_active = false;

    DolphinViewBridge *m_bridge; // outlives the contexts, which use it
    WhaleViewContextImpl *m_dolphinViewContext;
    DolphinViewAdapter *m_dolphinViewAdapter;

    QString m_pluginId;
    Orcinus::ViewPlugin *m_plugin = nullptr; // owned by the registry, never unloaded
    std::unique_ptr<WhaleViewContextImpl> m_pluginContext;
    std::unique_ptr<Orcinus::View> m_pluginView;

    // State of the DolphinView taken away while a plugin view is shown.
    QPointer<QWidget> m_dolphinViewFocusProxy;
    QList<QPointer<QWidget>> m_disabledDolphinViewChildren;

    // The views of the current location: which one is shown, and their states.
    WhaleViewsState m_views;
    // While a stored state is being applied, the outgoing view's state belongs to the
    // previous location and must not end up in m_views.
    bool m_applyingState = false;
    RestoreInfo m_lastRestore;
    QString m_viewOrigin = QStringLiteral("initial");
    // The first location of the view area did not go through unwrapLocationState(): its
    // preferred view is shown once the host is part of its window, unless a session, the
    // history or the user decided about the view before.
    bool m_initialPreferencePending = true;

    // F1: the content scope of the file list at the current location.
    WhaleRecursiveContent *m_recursiveContent;
    WhaleContentScope m_contentScope = WhaleContentScope::CurrentFolder;
    QString m_contentScopeOrigin = QStringLiteral("initial");
    int m_holdRecursiveContent = 0; // > 0 while view and scope are being decided together

    // The drag over a plugin view without a destination that was explained already.
    QPointer<const QMimeData> m_explainedDrag;
};

#endif
