/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "orcinus/treenode.h"
#include "orcinus/treenode_p.h"

#include <QFile>

namespace Orcinus
{
TreeNode::TreeNode() = default;
TreeNode::~TreeNode() = default;
TreeNode::TreeNode(const TreeNode &other) = default;
TreeNode &TreeNode::operator=(const TreeNode &other) = default;

TreeNode::TreeNode(const QExplicitlySharedDataPointer<const TreeNodeData> &data)
    : d(data)
{
}

bool TreeNode::isNull() const
{
    return !d;
}

QUrl TreeNode::url() const
{
    return d ? QUrl::fromLocalFile(path()) : QUrl();
}

QString TreeNode::path() const
{
    return d ? QFile::decodeName(d->encodedPath()) : QString();
}

QString TreeNode::name() const
{
    if (!d) {
        return {};
    }
    if (!d->parentPath.isEmpty()) {
        return QFile::decodeName(d->name);
    }
    // The root: the last part of its path.
    const QString path = QFile::decodeName(d->name);
    const qsizetype slash = path.lastIndexOf(QLatin1Char('/'));
    return slash < 0 || path.size() == 1 ? path : path.mid(slash + 1);
}

TreeNode::Type TreeNode::type() const
{
    return d ? d->type : Type::Other;
}

bool TreeNode::isDirectory() const
{
    return d && d->type == Type::Directory;
}

int TreeNode::depth() const
{
    return d ? d->depth : 0;
}

qint64 TreeNode::size() const
{
    return d ? d->size : 0;
}

qint64 TreeNode::totalSize() const
{
    return d ? d->totalSize : 0;
}

int TreeNode::fileCount() const
{
    return d ? d->fileCount : 0;
}

int TreeNode::directoryCount() const
{
    return d ? d->directoryCount : 0;
}

bool TreeNode::isComplete() const
{
    return !d || d->complete;
}

QList<TreeNode> TreeNode::children() const
{
    return d ? d->children : QList<TreeNode>();
}
}
