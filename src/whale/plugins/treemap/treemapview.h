/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef TREEMAPVIEW_H
#define TREEMAPVIEW_H

#include "orcinus/fileoperations.h"
#include "orcinus/selection.h"
#include "orcinus/treescanner.h"
#include "orcinus/view.h"
#include "treemaplayout.h"
#include "treemaprenderer.h"

#include <QElapsedTimer>
#include <QImage>
#include <QPointer>
#include <QUrl>
#include <QVariantMap>
#include <QWidget>

#include <optional>

class QCheckBox;
class QComboBox;
class QLabel;
class QMenu;
class QTimer;
class QToolButton;
class TreemapView;

/**
 * The area that shows the treemap, and its mouse and keyboard input.
 *
 * The layout is made again only when the shown tree or the size changes, and the
 * image only when the layout or a display option changes (both lazily, before the next
 * paint or hit test). Hovering and selecting only paint outlines on top of the image.
 */
class TreemapCanvas : public QWidget
{
public:
    explicit TreemapCanvas(TreemapView *view);

    /// The tree or the root of the layout has changed.
    void invalidateLayout();
    /// A display option (colors, labels) has changed.
    void invalidateImage();

    /// Lays out and renders now if needed (also for hit tests).
    void ensureLayout();
    const TreemapLayout &layout() const
    {
        return m_layout;
    }

    /// The index of the cell under @p position, -1 for none.
    int cellAt(const QPointF &position);
    /// The cell that shows @p url, or the cell of the deepest folder above it that is shown.
    int cellFor(const QUrl &url);
    /// Sets the hovered cell (-1 for none) and repaints its outline.
    void setHoveredCell(int index);
    int hoveredCell() const
    {
        return m_hoveredCell;
    }
    /// The cell of the view's selection (cellFor()), -1 for none.
    int selectedCell();

    qint64 lastLayoutMicroseconds() const
    {
        return m_layoutMicroseconds;
    }
    qint64 lastRenderMicroseconds() const
    {
        return m_renderMicroseconds;
    }
    qint64 lastPaintMicroseconds() const
    {
        return m_paintMicroseconds;
    }
    int layoutCount() const
    {
        return m_layoutCount;
    }

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    void paintMessage(QPainter &painter, const QString &text);
    void showMenuForSelection();

    TreemapView *const m_view;
    TreemapLayout m_layout;
    TreemapRenderer m_renderer;
    QImage m_image;
    bool m_layoutValid = false;
    bool m_imageValid = false;
    int m_hoveredCell = -1;
    // Where the pointer is on the canvas, while it is on it; the hovered cell follows it
    // through changes of the layout.
    std::optional<QPointF> m_pointer;
    int m_wheelDelta = 0;
    qint64 m_layoutMicroseconds = 0;
    qint64 m_renderMicroseconds = 0;
    qint64 m_paintMicroseconds = 0;
    int m_layoutCount = 0;
    // The cell of the view's selection, cached per layout.
    int m_selectedCell = -1;
    int m_selectedCellLayout = -1;
    QUrl m_selectedCellUrl;
};

/**
 * The widget of the treemap view: a small bar (zoom, the zoomed folder, the entry under
 * the pointer, display options) above the TreemapCanvas.
 *
 * The invokable methods describe the view for Whale's development tools, which only
 * see the widget through Qt's meta-object system; they change nothing.
 */
class TreemapWidget : public QWidget
{
    Q_OBJECT

public:
    explicit TreemapWidget(TreemapView *view);

    /// The state of the view as a map of plain values (status, roots, cells, hover, selection, ...).
    Q_INVOKABLE QVariantMap treemapState() const;
    /// The rectangle of the cell that shows @p url in canvas coordinates; empty if none does.
    Q_INVOKABLE QRect cellRect(const QUrl &url) const;
    /// The entry at @p position in canvas coordinates; empty for none or a rest cell.
    Q_INVOKABLE QUrl urlAt(const QPoint &position) const;
    /// The entries of the context menu for @p url (name, text, enabled), without showing it;
    /// empty if there is no menu for @p url.
    Q_INVOKABLE QVariantList contextMenuEntries(const QUrl &url) const;

private:
    TreemapView *const m_view;
};

/**
 * @brief A treemap of the folder tree below the location, as cushions.
 *
 * The tree comes from the context's Orcinus::TreeScanner (and with it from the host's cache);
 * the view scans again when the location changes or is reloaded (F5). Each entry is a
 * rectangle with an area proportional to its total size, nested in the rectangle of its
 * folder (TreemapLayout), shaded as a cushion (TreemapRenderer).
 *
 * Input:
 * - Hover: outlines the entry and describes it in Whale's information panel and status
 *   bar (Orcinus::ViewContext::requestItemInfo()), also below the listing.
 * - Click: selects the entry. The selection belongs to the view and may be deep (below
 *   the listing); only an entry of the listing also becomes Whale's selection. Whale's
 *   actions on selected items and their shortcuts act on the treemap's selection
 *   (selectedItems(), RecursiveContent; T2).
 * - Right click, the Menu key: the treemap's own context menu for the selected entry
 *   (selected first by a right click). Its operations name the entry explicitly
 *   (Orcinus::FileOperations), so they act on exactly that entry, deep or not. After an
 *   operation that changes files, the treemap scans again.
 * - Enter: opens the selected entry (a folder as the new location, a file with its
 *   application). Double click: opens the folder (or the folder of the file) as the new location.
 * - Wheel, +/-, the zoom button: zooms in and out of folders within the treemap, without
 *   changing the location.
 * - Arrow keys: Left/Right go to the neighbors, Up to the folder, Down to the largest entry.
 *
 * Linked with the other view of a split view (LinkedSelection), the treemap shows one entry of
 * the other view's selection, also deep, and the other view shows the treemap's selection.
 *
 * The state (saveState()) is the zoomed folder, the selected entry, the color mode and
 * whether names are shown.
 */
class TreemapView : public Orcinus::View
{
public:
    enum class Status {
        Unsupported, ///< not a local folder
        Scanning,
        Ready,
        Empty, ///< nothing with a size below the location
        Failed,
    };

    explicit TreemapView(Orcinus::ViewContext *context, QObject *parent = nullptr);
    ~TreemapView() override;

    QWidget *widget() override;
    Orcinus::ViewCapabilities capabilities() const override;
    QByteArray saveState() const override;
    void restoreState(const QByteArray &state) override;
    QList<QUrl> selectedItems() const override;
    void showLinkedSelection(const Orcinus::Selection &selection) override;

    Status status() const
    {
        return m_status;
    }
    QString statusText() const;
    /// The root of the layout: the scanned tree, or the folder zoomed into.
    Orcinus::TreeNode layoutRoot() const
    {
        return m_zoomNode;
    }
    TreemapRenderer::Options renderOptions() const;

    // Input from the canvas
    void hoverCell(int index);
    void selectCell(int index);
    void selectUrl(const QUrl &url);
    void openCell(int index);
    void openSelection();
    void zoomTowards(int index);
    void zoomIn();
    void zoomOut();
    void moveSelection(int key);
    void clearSelection();
    /// The context menu of the entry @p url at @p globalPos (none for the location itself).
    void showContextMenu(const QUrl &url, const QPoint &globalPos);
    /// A new context menu of @p url (owned by @p parent), or null if there is none.
    QMenu *createContextMenu(const QUrl &url, QWidget *parent);

    QUrl selectedUrl() const
    {
        return m_selected;
    }
    QVariantMap state() const;
    TreemapCanvas *canvas() const
    {
        return m_canvas;
    }

private:
    void startScan(bool keepView);
    void slotFinished(const Orcinus::TreeNode &root);
    void slotFailed(Orcinus::TreeScanner::Error error, const QString &message);
    void slotSelectionChanged(const Orcinus::Selection &selection);
    void slotOperationFinished(Orcinus::FileOperations::Operation operation,
                               const QList<QUrl> &urls,
                               Orcinus::FileOperations::Result result,
                               const QList<QUrl> &newUrls);
    void setStatus(Status status);
    void setSelected(const QUrl &url);
    void setZoomPath(const QStringList &path);
    void applyPendingState();
    void updateBar();
    void reportInfo(bool force = false);
    bool relativePath(const QUrl &url, QStringList *parts) const;
    QUrl urlOf(const QStringList &relativePath) const;
    bool isListed(const QUrl &url) const;
    Orcinus::TreeNode nodeAt(const QStringList &relativePath) const;
    QUrl folderOf(int cell) const;

    QPointer<TreemapWidget> m_widget;
    TreemapCanvas *m_canvas;
    QToolButton *m_zoomOutButton;
    QLabel *m_pathLabel;
    QLabel *m_infoLabel;
    QComboBox *m_colorModeBox;
    QCheckBox *m_labelsBox;
    QTimer *m_loadingTimer;

    Orcinus::TreeScanner *const m_scanner;
    Orcinus::FileOperations *const m_operations;
    int m_operationScans = 0;
    QString m_lastOperation;
    Status m_status = Status::Scanning;
    QString m_error;
    int m_progress = 0;
    QUrl m_scanUrl;
    QElapsedTimer m_scanClock;
    qint64 m_lastScanMs = -1;
    int m_finishedScans = 0;
    // Shown only if the scan takes a moment, so a cache hit does not flicker.
    bool m_showLoading = false;

    Orcinus::TreeNode m_tree;
    QStringList m_zoomPath;
    Orcinus::TreeNode m_zoomNode;
    QUrl m_selected;
    QUrl m_infoUrl;

    // A restored state that waits for its tree.
    bool m_hasPendingState = false;
    QStringList m_pendingZoomPath;
    QStringList m_pendingSelection;
    bool m_pendingSelectionSet = false;

    TreemapRenderer::ColorMode m_colorMode = TreemapRenderer::ColorMode::FileType;
    bool m_showLabels = true;
};

#endif
