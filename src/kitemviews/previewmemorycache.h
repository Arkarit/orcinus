/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef PREVIEWMEMORYCACHE_H
#define PREVIEWMEMORYCACHE_H

#include "dolphin_export.h"

#include <QCache>
#include <QImage>
#include <QStringList>

#include <optional>

class KFileItem;

/**
 * @brief Keeps the previews shown last in memory, for all views of the process.
 *
 * KIO caches previews on disk only and loads them one by one. With this cache the
 * previews of a folder that is entered again are there at once.
 *
 * An entry is only valid for the modification time and size its file had. Folders are
 * not cached: their previews depend on their contents.
 */
class DOLPHIN_EXPORT PreviewMemoryCache
{
public:
    struct Preview {
        QImage image; // as delivered by KIO::PreviewJob
        bool supportsSequencing = false;
    };

    static PreviewMemoryCache &instance();

    /** @return The preview of the file as @p item describes it, if it is still there. */
    std::optional<Preview> find(const KFileItem &item, const QSize &size, qreal devicePixelRatio, const QStringList &plugins);
    void insert(const KFileItem &item, const QSize &size, qreal devicePixelRatio, const QStringList &plugins, const Preview &preview);

private:
    PreviewMemoryCache();

    static QString key(const KFileItem &item, const QSize &size, qreal devicePixelRatio);
    void setPlugins(const QStringList &plugins);

    QCache<QString, Preview> m_previews; // the cost is in KiB
    QStringList m_plugins;
};

#endif
