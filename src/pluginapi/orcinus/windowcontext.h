/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#ifndef ORCINUS_WINDOWCONTEXT_H
#define ORCINUS_WINDOWCONTEXT_H

#include "orcinus/orcinusplugins_export.h"

#include <QList>
#include <QObject>
#include <QUrl>

#include <memory>

class QWidget;

namespace Orcinus
{
class WindowContextPrivate;

/**
 * @brief The interface of a main window for its WindowExtensions.
 *
 * "The active view" is the view the user works in: the current tab, and in a split view the
 * half that has the focus. The context follows it; its signals are also emitted when another
 * tab or the other half becomes active.
 *
 * Implemented by Orcinus; a plugin never creates one.
 */
class ORCINUSPLUGINS_EXPORT WindowContext : public QObject
{
    Q_OBJECT

public:
    /**
     * Where openUrl() opens a folder.
     */
    enum class OpenTarget {
        ActiveView, ///< in the active view
        NewTab, ///< in a new tab, which becomes the current one
        OtherView, ///< in the other half of the split view, which is opened if needed
    };
    Q_ENUM(OpenTarget)

    /**
     * What revealItems() does with folders it has expanded before.
     */
    enum class Reveal {
        Expand, ///< they stay expanded
        ExpandAndCollapse, ///< they are collapsed when they are no longer needed
    };
    Q_ENUM(Reveal)

    ~WindowContext() override;

    /**
     * @return The folder shown by the active view.
     */
    virtual QUrl url() const = 0;

    /**
     * @return The items selected in the active view.
     */
    virtual QList<QUrl> selectedItems() const = 0;

    /**
     * Opens the folder @p url.
     */
    virtual void openUrl(const QUrl &url, OpenTarget target = OpenTarget::ActiveView) = 0;

    /**
     * Selects @p urls in the active view, replacing its selection, and makes the first one the
     * current item. Items of the shown folder are selected at once; if openUrl() was just
     * called, the items of the new folder are selected once it has been listed.
     */
    virtual void selectItems(const QList<QUrl> &urls) = 0;

    /**
     * Selects @p urls in the active view like selectItems(), also if they are in subfolders: the
     * view stays in its folder and expands the subfolders. The items are selected once they are
     * listed, unless the user has selected something else by then. Items that are not shown,
     * e.g. hidden files, are left out. Right after openUrl(), it waits until the new folder is
     * listed, so a plugin can go to a folder above and reveal the items there.
     *
     * If the first item is not below the shown folder, or the view cannot expand folders (e.g.
     * Icons), the view goes to the folder of the first item and selects those of @p urls that
     * are in it.
     *
     * With Reveal::ExpandAndCollapse, the folders that earlier calls have expanded are collapsed
     * unless they lead to @p urls. Folders the user has expanded, and the folders around them,
     * always stay expanded.
     */
    virtual void revealItems(const QList<QUrl> &urls, Reveal mode = Reveal::Expand) = 0;

    /**
     * Asks the version control plugins again for the states of the shown items, in all views
     * of the window, e.g. after a commit that the plugin's KVersionControlPlugin did not report
     * by itself (itemVersionsChanged()).
     */
    virtual void refreshItemStates() = 0;

    /**
     * @return The main window, e.g. as parent for dialogs.
     */
    virtual QWidget *window() const = 0;

    /**
     * @return Whether the window has an AI panel that askAi() can use.
     */
    virtual bool isAiAvailable() const = 0;

    /**
     * Prepares a message to the AI agent, e.g. "Suggest a commit message for the staged
     * changes": shows the AI panel and puts @p prompt into its input field, after what the user
     * already typed there. It is never sent by itself: the user completes and sends it. The
     * plugin does not see the answer; the agent works with the plugin's AI tools instead (see
     * WindowExtension::aiTools()). Does nothing if isAiAvailable() is false.
     */
    virtual void askAi(const QString &prompt) = 0;

Q_SIGNALS:
    /**
     * Is emitted when the active view shows another folder, or another view became active.
     */
    void urlChanged(const QUrl &url);

    /**
     * Is emitted when the selection of the active view changed, or another view became active.
     */
    void selectionChanged(const QList<QUrl> &selectedItems);

protected:
    explicit WindowContext(QObject *parent = nullptr);

private:
    const std::unique_ptr<WindowContextPrivate> d;
};

}

#endif
