/*
 * SPDX-FileCopyrightText: 2011 Peter Penz <peter.penz19@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "dolphinitemlistview.h"

#include "dolphin_columnsmodesettings.h"
#include "dolphin_compactmodesettings.h"
#include "dolphin_contentdisplaysettings.h"
#include "dolphin_detailsmodesettings.h"
#include "dolphin_generalsettings.h"
#include "dolphin_iconsmodesettings.h"
#include "dolphinfileitemlistwidget.h"
#include "filenamehighlighter.h"
#include "filenamehighlightingsettings.h"
#include "kitemviews/kfileitemmodel.h"
#include "settings/viewmodes/viewmodesettings.h"
#include "zoomlevelinfo.h"

#include <KIO/PreviewJob>
#include <QtMath>

DolphinItemListView::DolphinItemListView(QGraphicsWidget *parent)
    : KFileItemListView(parent)
    , m_zoomLevel(0)
{
    const FileNameHighlightingSettings highlighting = FileNameHighlightingSettings::load();
    m_fileNameHighlighter = std::make_shared<const FileNameHighlighter>(highlighting.enabled, highlighting.rules);
    loadExpansionTint();
    // Whale (#37): readSettings() only runs when the settings change, not for a new view.
    setSkipFolderPreviewsForSmallIcons(GeneralSettings::skipFolderPreviewsForSmallIcons());

    DolphinItemListView::updateFont();
    updateGridSize();
    updateExpansionTintColors();
}

DolphinItemListView::~DolphinItemListView()
{
    writeSettings();
}

void DolphinItemListView::setZoomLevel(int level)
{
    if (level < ZoomLevelInfo::minimumLevel()) {
        level = ZoomLevelInfo::minimumLevel();
    } else if (level > ZoomLevelInfo::maximumLevel()) {
        level = ZoomLevelInfo::maximumLevel();
    }

    const bool useGlobalViewProps = GeneralSettings::globalViewProps();
    ViewModeSettings settings = viewModeSettings();

    // The size belonging to the requested zoom level must be applied even when the zoom level
    // itself did not change: m_iconSize/m_previewSize may still be unset, e.g. because this is
    // the first call for the current view mode. Otherwise the view would keep using a stale size.
    const int size = ZoomLevelInfo::iconSizeForZoomLevel(level);
    bool changed = (level != m_zoomLevel);

    if (previewsShown()) {
        changed = changed || (m_previewSize != size);
        m_previewSize = size;
        // Only update the icon size settings if we're using global view props
        // to prevent inconsistent state on zoom level changes
        if (useGlobalViewProps) {
            settings.setPreviewSize(m_previewSize);
        }
    } else {
        // Same as above
        changed = changed || (m_iconSize != size);
        m_iconSize = size;
        if (useGlobalViewProps) {
            settings.setIconSize(m_iconSize);
        }
    }

    if (!changed) {
        return;
    }

    m_zoomLevel = level;

    updateGridSize();
}

int DolphinItemListView::zoomLevel() const
{
    return m_zoomLevel;
}

void DolphinItemListView::setViewMode(DolphinView::Mode mode)
{
    if (m_viewMode == mode) {
        return;
    }

    m_viewMode = mode;

    updateFont();
    updateGridSize();
}

ViewModeSettings DolphinItemListView::viewModeSettings() const
{
    return m_viewMode ? ViewModeSettings(*m_viewMode) : ViewModeSettings(itemLayout());
}

void DolphinItemListView::setEnabledSelectionToggles(DolphinItemListView::SelectionTogglesEnabled selectionTogglesEnabled)
{
    m_selectionTogglesEnabled = selectionTogglesEnabled;
    switch (m_selectionTogglesEnabled) {
    case True: {
        setEnabledSelectionToggles(true);
        return;
    }
    case False: {
        setEnabledSelectionToggles(false);
        return;
    }
    case FollowSetting: {
        setEnabledSelectionToggles(GeneralSettings::showSelectionToggle());
        return;
    }
    }
}

void DolphinItemListView::readSettings()
{
    // We load the settings for all view modes now because we don't load them when the view mode changes.
    IconsModeSettings::self()->load();
    CompactModeSettings::self()->load();
    DetailsModeSettings::self()->load();
    ColumnsModeSettings::self()->load();

    ContentDisplaySettings::self()->load();

    beginTransaction();

    setEnabledSelectionToggles(m_selectionTogglesEnabled);
    setHighlightEntireRow(itemLayoutHighlightEntireRow(itemLayout()));
    setSupportsItemExpanding(itemLayoutSupportsItemExpanding(itemLayout()));
    setDragFromAnywhereOnRow(itemLayout() == DetailsLayout && DetailsModeSettings::dragFromAnywhereOnRow());

    updateFont();
    updateGridSize();

    const KConfigGroup globalConfig(KSharedConfig::openConfig(), QStringLiteral("PreviewSettings"));
    setEnabledPlugins(globalConfig.readEntry("Plugins", KIO::PreviewJob::defaultPlugins()));
    setSkipFolderPreviewsForSmallIcons(GeneralSettings::skipFolderPreviewsForSmallIcons());

    const FileNameHighlightingSettings highlighting = FileNameHighlightingSettings::load();
    if (!m_fileNameHighlighter || m_fileNameHighlighter->isEnabled() != highlighting.enabled || m_fileNameHighlighter->rules() != highlighting.rules) {
        setFileNameHighlighter(std::make_shared<const FileNameHighlighter>(highlighting.enabled, highlighting.rules));
    }

    loadExpansionTint();
    updateExpansionTintColors();
    endTransaction();
}

void DolphinItemListView::setFileNameHighlighter(std::shared_ptr<const FileNameHighlighter> highlighter)
{
    m_fileNameHighlighter = std::move(highlighter);
    invalidateItemAppearance();
}

const FileNameHighlighter *DolphinItemListView::fileNameHighlighter() const
{
    return m_fileNameHighlighter.get();
}

void DolphinItemListView::writeSettings()
{
    IconsModeSettings::self()->save();
    CompactModeSettings::self()->save();
    DetailsModeSettings::self()->save();
    ColumnsModeSettings::self()->save();
}

KItemListWidgetCreatorBase *DolphinItemListView::defaultWidgetCreator() const
{
    return new KItemListWidgetCreator<DolphinFileItemListWidget>();
}

bool DolphinItemListView::itemLayoutHighlightEntireRow(ItemLayout layout) const
{
    return layout == DetailsLayout && DetailsModeSettings::highlightEntireRow();
}

bool DolphinItemListView::itemLayoutSupportsItemExpanding(ItemLayout layout) const
{
    // Whale: also the compact view (CX1)
    return (layout == DetailsLayout && DetailsModeSettings::expandableFolders()) || (layout == CompactLayout && CompactModeSettings::expandableFolders());
}

void DolphinItemListView::onItemLayoutChanged(ItemLayout current, ItemLayout previous)
{
    setHeaderVisible(current == DetailsLayout);
    setDragFromAnywhereOnRow(current == DetailsLayout && DetailsModeSettings::dragFromAnywhereOnRow());

    updateFont();
    updateGridSize();
    loadExpansionTint();
    updateExpansionTintColors();

    KFileItemListView::onItemLayoutChanged(current, previous);
}

void DolphinItemListView::onPreviewsShownChanged(bool shown)
{
    Q_UNUSED(shown)
    updateGridSize();
}

void DolphinItemListView::onVisibleRolesChanged(const QList<QByteArray> &current, const QList<QByteArray> &previous)
{
    KFileItemListView::onVisibleRolesChanged(current, previous);
    updateGridSize();
}

void DolphinItemListView::onModelChanged(KItemModelBase *current, KItemModelBase *previous)
{
    KFileItemListView::onModelChanged(current, previous);

    if (auto previousFileItemModel = qobject_cast<KFileItemModel *>(previous)) {
        disconnect(previousFileItemModel, &KFileItemModel::directoryLoadingStarted, this, nullptr);
    }
    if (auto fileItemModel = qobject_cast<KFileItemModel *>(current)) {
        // File systems can be mounted and unmounted while the view exists.
        connect(fileItemModel, &KFileItemModel::directoryLoadingStarted, this, [this]() {
            if (m_fileNameHighlighter) {
                m_fileNameHighlighter->clearFileSystemCache();
            }
        });
    }
}

bool DolphinItemListView::itemSizeHintUpdateRequired(const QSet<QByteArray> &changedRoles) const
{
    if (KFileItemListView::itemSizeHintUpdateRequired(changedRoles)) {
        return true;
    }

    if (!m_fileNameHighlighter || !m_fileNameHighlighter->affectsFont()) {
        return false;
    }

    // A refreshed item whose permissions changed, which might change the font of its
    // name, reports either no changed roles or only a changed icon name. The MIME type
    // of an item is also determined together with its icon.
    return changedRoles.isEmpty() || changedRoles.contains("iconName");
}

void DolphinItemListView::updatePalette()
{
    // Color scheme roles might resolve to different colors now.
    if (m_fileNameHighlighter) {
        m_fileNameHighlighter->clearColorCache();
    }
    KFileItemListView::updatePalette();
    // The presets are mixed into the base color of the palette.
    updateExpansionTintColors();
}

void DolphinItemListView::loadExpansionTint()
{
    switch (itemLayout()) {
    case CompactLayout:
        m_expansionTint = ExpansionTintSettings::load(KSharedConfig::openConfig(), ExpansionTintSettings::View::Compact);
        break;
    case DetailsLayout:
        m_expansionTint = ExpansionTintSettings::load(KSharedConfig::openConfig(), ExpansionTintSettings::View::Details);
        break;
    default:
        m_expansionTint.reset();
        break;
    }
}

void DolphinItemListView::updateExpansionTintColors()
{
    if (!m_expansionTint) {
        setExpansionTintColors({});
        setExpansionNameOpacity(0);
        setTreeLinesShown(true);
        return;
    }
    setExpansionTintColors(m_expansionTint->colors(palette()));
    setExpansionNameOpacity(m_expansionTint->namesShown() ? m_expansionTint->nameOpacity / 100.0 : 0);
    // The lines of the tree would cross the colors and names; only the classic look has them.
    setTreeLinesShown(m_expansionTint->preset == ExpansionTintSettings::Preset::Classic);
}

void DolphinItemListView::updateFont()
{
    const ViewModeSettings settings = viewModeSettings();
    KItemListStyleOption option = styleOption();

    if (settings.useSystemFont()) {
        KItemListView::updateFont();
        option.font = font();
    } else {
        option.font = settings.viewFont();
    }

    option.fontMetrics = QFontMetrics(option.font);
    setStyleOption(option);
}

void DolphinItemListView::updateGridSize()
{
    const ViewModeSettings settings = viewModeSettings();
    const bool useGlobalViewProps = GeneralSettings::globalViewProps();

    // Calculate the size of the icon
    // Only use zoom stored in settings if we're using global view props
    const int configuredSize = previewsShown() ? settings.previewSize() : settings.iconSize();
    // The cached size is the per-folder zoom, shared by every view mode, so the fallback below must
    // not be stored: it would reach the other modes as though the folder carried it.
    const int cachedSize = previewsShown() ? m_previewSize : m_iconSize;
    const int iconSize = (useGlobalViewProps || cachedSize <= 0) ? configuredSize : cachedSize;
    m_zoomLevel = ZoomLevelInfo::zoomLevelForIconSize(QSize(iconSize, iconSize));
    KItemListStyleOption option = styleOption();

    const int padding = 2;
    // Whale: information density (ID1). The density changes only the vertical padding; the custom
    // line height applies to the Compact and Details layouts.
    const int verticalPadding = settings.verticalPadding();
    const int lineHeightPercent = itemLayout() == KFileItemListView::IconsLayout ? 100 : settings.lineHeightPercent();
    option.verticalPadding = verticalPadding;
    option.lineHeightPercent = lineHeightPercent;
    int horizontalMargin = 0;
    int verticalMargin = 0;

    // Calculate the item-width and item-height
    int itemWidth;
    int itemHeight;
    int maxTextLines = 0;
    int maxTextWidth = 0;

    switch (itemLayout()) {
    case KFileItemListView::IconsLayout: {
        // an exponential factor based on zoom, 0 -> 1, 4 -> 1.36 8 -> ~1.85, 16 -> 3.4
        auto zoomFactor = qExp(m_zoomLevel / 13.0);
        // Measure '0' (1ch) instead of averageCharWidth(), which is skewed ~1.7x
        // wider in CJK fonts, and allocate 8 character widths per text width step.
        const int charWidth = option.fontMetrics.horizontalAdvance(u'0');
        // 48 is chosen as the magic number here to give more room for the text to be readable
        itemWidth = 48 + IconsModeSettings::textWidthIndex() * 8 * charWidth * zoomFactor;

        if (itemWidth < iconSize + padding * 2 * zoomFactor) {
            itemWidth = iconSize + padding * 2 * zoomFactor;
        }

        itemHeight = verticalPadding * 3 + iconSize + option.fontMetrics.lineSpacing();

        // Compact spacing keeps the room for the names and narrows the gap between items.
        const auto margin = IconsModeSettings::compactSpacing() ? padding * 2 : style()->pixelMetric(QStyle::PM_SizeGripSize);
        horizontalMargin = margin;
        verticalMargin = margin;
        maxTextLines = IconsModeSettings::maximumTextLines();
        break;
    }
    case KFileItemListView::CompactLayout: {
        itemWidth = padding * 4 + iconSize + option.fontMetrics.height() * 5;
        const int textLinesCount = visibleRoles().count();
        itemHeight = verticalPadding * 2 + qMax(iconSize, textLinesCount * option.scaledLineHeight(option.fontMetrics.lineSpacing()));

        if (CompactModeSettings::maximumTextWidthIndex() > 0) {
            // A restriction is given for the maximum width of the text (0 means
            // having no restriction)
            maxTextWidth = option.fontMetrics.height() * 10 * CompactModeSettings::maximumTextWidthIndex();
        }

        // Whale: information density (ID3). The gap between the columns shrinks with the
        // vertical padding: 8 px at Normal as in Dolphin, 6 at Compact, 4 at Very compact. It
        // never gets lower, so that a name does not run into the icon of the next column.
        horizontalMargin = 4 + 2 * verticalPadding;
        break;
    }
    case KFileItemListView::DetailsLayout: {
        itemWidth = -1;
        itemHeight = verticalPadding * 2 + qMax(iconSize, option.scaledLineHeight(option.fontMetrics.lineSpacing()));
        break;
    }
    default:
        itemWidth = -1;
        itemHeight = -1;
        Q_ASSERT(false);
        break;
    }

    // Apply the calculated values
    option.padding = padding;
    option.horizontalMargin = horizontalMargin;
    option.verticalMargin = verticalMargin;
    option.iconSize = iconSize;
    option.maxTextLines = maxTextLines;
    option.maxTextWidth = maxTextWidth;
    // The folders that lead to the active column are told apart from the selection in it.
    option.neutralInactiveSelection = m_viewMode == DolphinView::ColumnsView;
    beginTransaction();
    setStyleOption(option);
    setItemSize(QSizeF(itemWidth, itemHeight));
    endTransaction();
}

#include "moc_dolphinitemlistview.cpp"
