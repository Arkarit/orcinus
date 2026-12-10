/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "orcinus/selection.h"

#include <QDebug>

namespace Orcinus
{
Selection::Selection() = default;

Selection::Selection(const QList<QUrl> &selected, const QUrl &current)
    : m_current(current)
{
    for (const QUrl &url : selected) {
        if (!m_selected.contains(url)) {
            m_selected.append(url);
        }
    }
}

QList<QUrl> Selection::selected() const
{
    return m_selected;
}

QUrl Selection::current() const
{
    return m_current;
}

bool Selection::isEmpty() const
{
    return m_selected.isEmpty();
}

bool Selection::contains(const QUrl &url) const
{
    return m_selected.contains(url);
}

bool Selection::operator==(const Selection &other) const
{
    return m_current == other.m_current && m_selected == other.m_selected;
}

bool Selection::operator!=(const Selection &other) const
{
    return !(*this == other);
}

QDebug operator<<(QDebug debug, const Selection &selection)
{
    QDebugStateSaver saver(debug);
    debug.nospace() << "Orcinus::Selection(" << selection.selected() << ", current " << selection.current() << ')';
    return debug;
}
}
