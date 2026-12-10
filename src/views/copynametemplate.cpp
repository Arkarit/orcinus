/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "copynametemplate.h"

#include "dolphin_generalsettings.h"

#include <KLocalizedString>

#include <QFileInfo>
#include <QMimeDatabase>
#include <QRegularExpression>

namespace
{
const QRegularExpression &counterRun()
{
    static const QRegularExpression run(QStringLiteral("#+"));
    return run;
}
}

CopyNameTemplate::CopyNameTemplate(const QString &nameTemplate, Position position)
    : m_template(nameTemplate)
    , m_position(position)
{
}

CopyNameTemplate CopyNameTemplate::fromSettings()
{
    const Position position =
        GeneralSettings::pasteRenamePosition() == GeneralSettings::EnumPasteRenamePosition::AfterName ? Position::AfterName : Position::BeforeExtension;
    return CopyNameTemplate(GeneralSettings::pasteRenameTemplate(), position);
}

QString CopyNameTemplate::validationError(const QString &nameTemplate)
{
    if (nameTemplate.isEmpty()) {
        return i18nc("@info", "The name template is empty.");
    }
    if (nameTemplate.contains(QLatin1Char('/'))) {
        return i18nc("@info", "The name template must not contain a slash (/).");
    }
    auto runs = counterRun().globalMatch(nameTemplate);
    int count = 0;
    while (runs.hasNext()) {
        runs.next();
        ++count;
    }
    if (count > 1) {
        return i18nc("@info", "The name template may contain only one counter (# or ###…).");
    }
    return QString();
}

bool CopyNameTemplate::isValid() const
{
    return validationError(m_template).isEmpty();
}

QString CopyNameTemplate::nameFor(const QString &fileName, bool isDir, int counter) const
{
    QString inserted = m_template;
    const QRegularExpressionMatch run = counterRun().match(inserted);
    if (run.hasMatch()) {
        inserted.replace(run.capturedStart(), run.capturedLength(), QStringLiteral("%1").arg(qMax(counter, 1), run.capturedLength(), 10, QLatin1Char('0')));
    } else if (counter > 0) {
        inserted += QStringLiteral(" (%1)").arg(counter);
    }

    if (m_position == Position::AfterName || isDir) {
        return fileName + inserted;
    }
    const QString suffix = QMimeDatabase().suffixForFileName(fileName);
    if (suffix.isEmpty() || suffix.size() + 1 >= fileName.size()) {
        return fileName + inserted;
    }
    // The extension keeps its own case, whatever case QMimeDatabase returns.
    const qsizetype stemLength = fileName.size() - suffix.size() - 1;
    return fileName.left(stemLength) + inserted + fileName.mid(stemLength);
}

QString CopyNameTemplate::freeName(const QString &fileName, bool isDir, const std::function<bool(const QString &)> &taken) const
{
    // With a counter in the template the first number is 1; without, the plain name comes first
    // and then " (2)".
    const bool hasCounter = counterRun().match(m_template).hasMatch();
    int counter = hasCounter ? 1 : 0;
    for (;;) {
        const QString name = nameFor(fileName, isDir, counter);
        if (!taken(name)) {
            return name;
        }
        counter = (counter == 0) ? 2 : counter + 1;
    }
}

QString CopyNameTemplate::freeNameInFolder(const QString &filePath, bool isDir, const QStringList &reserved) const
{
    const QFileInfo info(filePath);
    const QString folder = info.absolutePath() + QLatin1Char('/');
    return folder + freeName(info.fileName(), isDir, [&](const QString &name) {
               const QString path = folder + name;
               return reserved.contains(path) || QFileInfo::exists(path) || QFileInfo(path).isSymLink();
           });
}
