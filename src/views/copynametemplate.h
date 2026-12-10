/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef COPYNAMETEMPLATE_H
#define COPYNAMETEMPLATE_H

#include "dolphin_export.h"

#include <QString>

#include <functional>

/**
 * Whale (#31): names for copies of an item in its own folder, made from a name template such as
 * " (#)", "_####" or ".bak##".
 *
 * - A run of '#' is a counter, padded with zeros to the length of the run; the first free number
 *   from 1 on is taken ("photo_0001.jpg").
 * - A template without '#' is used as it is; if that name is taken, " (2)", " (3)", … follow.
 * - The template goes before the extension ("photo copy.jpg") or after the whole name
 *   ("photo.jpg.bak01"). The extension is the one QMimeDatabase knows for the name, so
 *   "archive.tar.gz" keeps ".tar.gz"; folders have none.
 */
class DOLPHIN_EXPORT CopyNameTemplate
{
public:
    enum class Position {
        BeforeExtension,
        AfterName,
    };

    CopyNameTemplate(const QString &nameTemplate, Position position);

    /**
     * @return The template of the settings (GeneralSettings::pasteRenameTemplate() and
     *         pasteRenamePosition()).
     */
    static CopyNameTemplate fromSettings();

    /**
     * @return Why @p nameTemplate cannot be used, for the user; empty if it can. A template
     *         must not be empty, must not contain '/' and has at most one run of '#'.
     */
    static QString validationError(const QString &nameTemplate);

    bool isValid() const;

    /**
     * @return The name of the copy of @p fileName with the counter @p counter (0: none).
     * @param isDir Folders have no extension.
     */
    QString nameFor(const QString &fileName, bool isDir, int counter) const;

    /**
     * @return The first name of a copy of @p fileName for which @p taken returns false.
     */
    QString freeName(const QString &fileName, bool isDir, const std::function<bool(const QString &)> &taken) const;

    /**
     * @return The path of the first free name for a copy of the local file @p filePath in its
     *         own folder; paths in @p reserved count as taken too (copies about to be made).
     */
    QString freeNameInFolder(const QString &filePath, bool isDir, const QStringList &reserved = {}) const;

private:
    QString m_template;
    Position m_position;
};

#endif
