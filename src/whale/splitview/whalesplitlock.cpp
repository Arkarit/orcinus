/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "whalesplitlock.h"

#include "dolphintabpage.h"
#include "dolphinviewcontainer.h"
#include "orcinus/selection.h"
#include "orcinus/view.h"
#include "views/dolphinview.h"
#include "whalefileviewtoolbar.h"
#include "whaletransientmessage.h"
#include "whaleviewhost.h"

#include <KLocalizedString>

#include <QEvent>
#include <QTimer>
#include <QToolButton>

WhaleSplitLock::WhaleSplitLock(DolphinTabPage *page)
    : QObject(page)
    , m_page(page)
    , m_button(new QToolButton)
{
    m_button->setObjectName(QStringLiteral("whale_split_lock_button"));
    m_button->setAutoRaise(true);
    m_button->setCheckable(true);
    m_button->setFocusPolicy(Qt::NoFocus); // as the buttons of a toolbar
    m_button->setIcon(QIcon::fromTheme(QStringLiteral("link")));
    m_button->hide();
    connect(m_button, &QToolButton::clicked, this, [this](bool checked) {
        setLocked(checked);
        // Refused: the button shows the state again.
        m_button->setChecked(m_locked);
    });

    // The views come and go as children of the splitter.
    if (DolphinViewContainer *container = page->primaryViewContainer()) {
        if (QWidget *splitter = container->parentWidget()) {
            splitter->installEventFilter(this);
        }
    }
    connect(page, &DolphinTabPage::activeViewChanged, this, &WhaleSplitLock::scheduleUpdate);
    update();
}

namespace
{
QUrl folderOf(const QUrl &url)
{
    return url.adjusted(QUrl::RemoveFilename | QUrl::StripTrailingSlash);
}

// E6 (LK7): whether @p container shows @p item where it is, without going into its folder.
bool showsInPlace(const DolphinViewContainer *container, const QUrl &item)
{
    const WhaleViewHost *host = container->viewHost();
    if (host && !host->isDolphinViewShown()) {
        // A view that shows more than the folder listing (the treemap) shows what is below it.
        if (host->currentView()->capabilities() & Orcinus::ViewCapability::RecursiveContent) {
            return container->url().isParentOf(item);
        }
        return folderOf(item) == container->url().adjusted(QUrl::StripTrailingSlash);
    }
    // The location, the flat view, and the folders the user has expanded.
    return container->view()->showsItem(item);
}
}

WhaleSplitLock::~WhaleSplitLock()
{
    delete m_button;
}

WhaleSplitLock *WhaleSplitLock::of(const DolphinTabPage *page)
{
    return page ? page->findChild<WhaleSplitLock *>(QString(), Qt::FindDirectChildrenOnly) : nullptr;
}

WhaleSplitLock::Lockability WhaleSplitLock::lockability(const DolphinViewContainer *container)
{
    if (!container) {
        return {};
    }
    const QUrl url = container->url();
    if (isSearchUrl(url)) {
        return {false, i18nc("@info", "Search results cannot be linked.")};
    }
    if (!url.isLocalFile()) {
        return {false, i18nc("@info", "Only local folders can be linked.")};
    }
    // The shown view has to show the selection of the other one (LK5).
    const WhaleViewHost *host = container->viewHost();
    if (host && !(host->currentView()->capabilities() & Orcinus::ViewCapability::LinkedSelection)) {
        return {false, i18nc("@info", "This view cannot be linked.")};
    }
    return {true, QString()};
}

bool WhaleSplitLock::isLocked() const
{
    return m_locked;
}

void WhaleSplitLock::setLocked(bool locked)
{
    if (locked == m_locked) {
        return;
    }
    if (locked) {
        // The views as they are now, e.g. right after the split view opened (a style).
        update();
        if (!m_page || !m_page->splitViewEnabled() || !lockability(m_left).lockable || !lockability(m_right).lockable) {
            return;
        }
    }
    m_locked = locked;
    m_movedView = nullptr;
    m_mirrored.reset();
    update();
    Q_EMIT lockedChanged(m_locked);
    if (m_locked) {
        // The other view goes where the active one is.
        DolphinViewContainer *active = m_page->activeViewContainer() == m_right ? m_right.data() : m_left.data();
        follow(active);
        mirror(active);
    }
}

QToolButton *WhaleSplitLock::button() const
{
    return m_button;
}

bool WhaleSplitLock::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::ChildAdded || event->type() == QEvent::ChildRemoved) {
        scheduleUpdate();
    }
    return QObject::eventFilter(watched, event);
}

void WhaleSplitLock::scheduleUpdate()
{
    if (m_updateScheduled) {
        return;
    }
    m_updateScheduled = true;
    QTimer::singleShot(0, this, [this]() {
        m_updateScheduled = false;
        update();
    });
}

void WhaleSplitLock::connectContainer(DolphinViewContainer *container)
{
    connectView(container);
    // Upstream's swapView() (columns view): the new view gets the connections and the lock's state.
    connect(container, &DolphinViewContainer::viewReplaced, this, [this, view = QPointer<DolphinViewContainer>(container)]() {
        if (view) {
            m_mirrored.reset();
            connectView(view);
            scheduleUpdate();
        }
    });
    if (WhaleViewHost *host = container->viewHost()) {
        connect(host, &WhaleViewHost::currentViewChanged, this, &WhaleSplitLock::scheduleUpdate, Qt::UniqueConnection);
        // The new view may not show the selection yet.
        connect(host, &WhaleViewHost::currentViewChanged, this, [this]() {
            m_mirrored.reset();
        });
        connect(host, &WhaleViewHost::capabilitiesChanged, this, &WhaleSplitLock::scheduleUpdate, Qt::UniqueConnection);
        // LK5: the selection of a plugin view that is its own (e.g. deep in the treemap).
        connect(host, &WhaleViewHost::viewSelectionChanged, this, [this, view = QPointer<DolphinViewContainer>(container)]() {
            if (view && m_page && m_page->activeViewContainer() == view) {
                mirror(view);
            }
        });
    }
    connect(container, &QObject::destroyed, this, &WhaleSplitLock::scheduleUpdate, Qt::UniqueConnection);
}

void WhaleSplitLock::connectView(DolphinViewContainer *container)
{
    // Whatever decides about the lockability: the location and the shown view.
    connect(container->view(), &DolphinView::urlChanged, this, &WhaleSplitLock::scheduleUpdate, Qt::UniqueConnection);
    connect(container->view(), &DolphinView::urlChanged, this, [this, view = QPointer<DolphinViewContainer>(container)]() {
        follow(view);
    });
    // LK4: what the user selects in the active view.
    connect(container->view(), &DolphinView::linkedSelectionChanged, this, [this, view = QPointer<DolphinViewContainer>(container)]() {
        if (view && m_page && m_page->activeViewContainer() == view) {
            mirror(view);
        }
    });
    // A1: why an item could not be added to the selection.
    connect(container->view(), &DolphinView::selectionLimited, this, [this, view = QPointer<DolphinViewContainer>(container)]() {
        if (!m_locked || !view) {
            return;
        }
        // The flat view does not show the folders the rule is about.
        const WhaleViewHost *host = view->viewHost();
        if (host && host->isRecursiveContentShown()) {
            WhaleTransientMessage::showIn(view,
                                          i18nc("@info",
                                                "While the views are linked, only items of one folder can be selected. This also applies to the flat view, "
                                                "which does not show the folders."));
        } else {
            WhaleTransientMessage::showIn(view, i18nc("@info", "While the views are linked, only items of one folder can be selected."));
        }
    });
}

DolphinViewContainer *WhaleSplitLock::otherView(const DolphinViewContainer *container) const
{
    if (!container) {
        return nullptr;
    }
    return container == m_left ? m_right.data() : container == m_right ? m_left.data() : nullptr;
}

void WhaleSplitLock::follow(DolphinViewContainer *leader)
{
    if (!m_following) {
        m_mirrored.reset(); // a selection of another location
        if (leader == m_movedView) {
            m_movedView = nullptr; // it went somewhere itself
        }
    }
    DolphinViewContainer *other = otherView(leader);
    if (!m_locked || m_following || !other) {
        return;
    }
    // Not where the views cannot be linked: the lock is released instead (E3, update()).
    if (!lockability(leader).lockable) {
        return;
    }
    const QUrl url = leader->url();
    if (other->url().adjusted(QUrl::StripTrailingSlash) == url.adjusted(QUrl::StripTrailingSlash)) {
        return; // also the way back of the other view's own change
    }
    m_following = true;
    // A view in the folder of a selection (E6) leaves it without an entry for it (E7).
    other->setUrlWithoutActivation(url, other == m_movedView);
    m_following = false;
    m_movedView = nullptr;
}

void WhaleSplitLock::mirror(DolphinViewContainer *source)
{
    DolphinViewContainer *other = otherView(source);
    if (!m_locked || m_mirroring || !other) {
        return;
    }
    const WhaleViewHost *sourceHost = source->viewHost();
    const Orcinus::Selection shown =
        sourceHost ? sourceHost->linkedSelection() : Orcinus::Selection(source->view()->selectedItems().urlList(), source->view()->currentItemUrl());
    const QList<QUrl> selected = shown.selected();
    const QSet<QUrl> selectedSet(selected.cbegin(), selected.cend());
    // #40: only a selected item counts as the current one: a click on the arrow of a folder makes
    // the folder the current item without selecting it.
    QUrl current = shown.current();
    if (!selectedSet.isEmpty() && !selectedSet.contains(current)) {
        current = m_mirrored && selectedSet.contains(m_mirrored->current) ? m_mirrored->current : selected.constFirst();
    }
    const Mirrored mirrored{selectedSet, current};
    if (m_mirrored == mirrored) {
        return; // e.g. only the indexes changed
    }
    // Without a selection, before and now, the other view does not go anywhere.
    const bool mayMove = !selectedSet.isEmpty() || (m_mirrored && !m_mirrored->selected.isEmpty());
    m_mirrored = mirrored;
    const Orcinus::Selection selection(selected, current);
    m_mirroring = true;
    // E6: where the other view cannot show the items, it goes into their folder (one folder, A1),
    // without an entry in its history (E7) and without taking the active view along. Only for
    // items of the active view's location: while it changes, its selection is of the old one.
    // Not where the views cannot be linked: the lock is released instead (E3, update()).
    const QUrl folder = folderOf(current);
    const QUrl location = source->url().adjusted(QUrl::StripTrailingSlash);
    if (mayMove && current.isValid() && lockability(source).lockable && (folder == location || location.isParentOf(folder)) && !showsInPlace(other, current)
        && folder != other->url().adjusted(QUrl::StripTrailingSlash)) {
        m_following = true;
        other->setUrlWithoutActivation(folder, other == m_movedView);
        m_following = false;
        m_movedView = folder == location ? nullptr : other;
    }
    if (WhaleViewHost *otherHost = other->viewHost()) {
        otherHost->showLinkedSelection(selection);
    } else {
        other->view()->showLinkedSelection(selection.selected(), selection.current());
    }
    m_mirroring = false;
}

void WhaleSplitLock::release(DolphinViewContainer *container, const QString &reason)
{
    m_locked = false;
    m_movedView = nullptr;
    if (container) {
        WhaleTransientMessage::showIn(container, i18nc("@info %1 is why", "The views are no longer linked. %1", reason));
    }
    Q_EMIT lockedChanged(false);
}

void WhaleSplitLock::update()
{
    if (!m_page || !m_button) {
        return;
    }
    const bool split = m_page->splitViewEnabled();
    DolphinViewContainer *left = m_page->primaryViewContainer();
    DolphinViewContainer *right = split ? m_page->secondaryViewContainer() : nullptr;
    for (DolphinViewContainer *container : {left, right}) {
        if (container && container != m_left && container != m_right) {
            connectContainer(container);
        }
    }
    m_left = left;
    m_right = right;

    const Lockability leftLockability = lockability(left);
    const Lockability rightLockability = lockability(right);
    if (m_locked) {
        if (!right) {
            release(nullptr, QString());
        } else if (!leftLockability.lockable) {
            release(left, leftLockability.reason);
        } else if (!rightLockability.lockable) {
            release(right, rightLockability.reason);
        }
    }

    // A1: while locked, a selection is in one folder.
    for (DolphinViewContainer *container : {left, right}) {
        if (container) {
            container->view()->setSelectionLimitedToOneFolder(m_locked);
            // Both show the same folder, each in its own view mode.
            container->view()->setViewModeKept(m_locked);
        }
    }

    // In the right view only.
    auto toolBar = right ? right->findChild<WhaleFileViewToolBar *>(QString(), Qt::FindDirectChildrenOnly) : nullptr;
    if (right != m_container) {
        if (m_container) {
            if (auto oldToolBar = m_container->findChild<WhaleFileViewToolBar *>(QString(), Qt::FindDirectChildrenOnly)) {
                oldToolBar->setLeadingWidget(nullptr);
            }
        }
        m_container = right;
    }

    const QString reason = !leftLockability.lockable ? leftLockability.reason : rightLockability.reason;
    const bool lockable = right && leftLockability.lockable && rightLockability.lockable;
    m_button->setEnabled(m_locked || lockable);
    m_button->setChecked(m_locked);
    m_button->setIcon(QIcon::fromTheme(m_locked ? QStringLiteral("link") : QStringLiteral("remove-link")));
    if (m_locked) {
        m_button->setToolTip(i18nc("@info:tooltip", "Unlink Views"));
    } else if (lockable) {
        m_button->setToolTip(i18nc("@info:tooltip", "Link Views: both views go to the same folder and select the same items"));
    } else {
        m_button->setToolTip(i18nc("@info:tooltip %1 is why", "The views cannot be linked. %1", reason));
    }
    if (toolBar) {
        m_button->setIconSize(toolBar->iconSize());
        toolBar->setLeadingWidget(m_button);
    } else {
        m_button->hide();
    }
}
