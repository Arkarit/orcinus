/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "previewmemorycache.h"

#include <KFileItem>

#include <QDateTime>

namespace
{
constexpr int MaximumCost = 128 * 1024; // KiB

// The modification time may only have a resolution of one second: a file written
// just now could change again without a new time.
constexpr qint64 MinimumAge = 2; // s
}

PreviewMemoryCache &PreviewMemoryCache::instance()
{
    static PreviewMemoryCache cache;
    return cache;
}

PreviewMemoryCache::PreviewMemoryCache()
    : m_previews(MaximumCost)
{
}

QString PreviewMemoryCache::key(const KFileItem &item, const QSize &size, qreal devicePixelRatio)
{
    const QDateTime modified = item.time(KFileItem::ModificationTime);
    if (item.isNull() || item.isDir() || !modified.isValid()) {
        return QString();
    }
    return QStringLiteral("%1|%2|%3|%4|%5")
        .arg(modified.toMSecsSinceEpoch())
        .arg(item.size())
        .arg(size.width())
        .arg(devicePixelRatio)
        .arg(item.url().toString(QUrl::FullyEncoded));
}

void PreviewMemoryCache::setPlugins(const QStringList &plugins)
{
    if (m_plugins != plugins) {
        m_plugins = plugins;
        m_previews.clear();
    }
}

std::optional<PreviewMemoryCache::Preview>
PreviewMemoryCache::find(const KFileItem &item, const QSize &size, qreal devicePixelRatio, const QStringList &plugins)
{
    setPlugins(plugins);
    const QString itemKey = key(item, size, devicePixelRatio);
    const Preview *preview = itemKey.isEmpty() ? nullptr : m_previews.object(itemKey);
    return preview ? std::make_optional(*preview) : std::nullopt;
}

void PreviewMemoryCache::insert(const KFileItem &item, const QSize &size, qreal devicePixelRatio, const QStringList &plugins, const Preview &preview)
{
    setPlugins(plugins);
    const QString itemKey = key(item, size, devicePixelRatio);
    if (itemKey.isEmpty() || preview.image.isNull() || item.time(KFileItem::ModificationTime).secsTo(QDateTime::currentDateTime()) < MinimumAge) {
        return;
    }
    m_previews.insert(itemKey, new Preview(preview), qMax(1, int(preview.image.sizeInBytes() / 1024)));
}
