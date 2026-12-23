/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "whaleaitoolstore.h"

#include "dolphinconfigsync.h"

#include "whaleaitoolbackend.h"

#include <KConfigGroup>

#include <QCryptographicHash>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QStandardPaths>

#include <algorithm>

namespace
{
constexpr qint64 MaxManifest = 64 * 1024;
constexpr int MaxName = 100;

const QString ManifestName = QStringLiteral("tool.json");
}

QString WhaleAiTool::entryPath() const
{
    return QDir(folder).filePath(entry);
}

WhaleAiToolStore::WhaleAiToolStore()
    : WhaleAiToolStore(defaultRoot(), KSharedConfig::openConfig())
{
}

WhaleAiToolStore::WhaleAiToolStore(const QString &root, KSharedConfigPtr config)
    : m_root(root)
    , m_config(std::move(config))
{
}

QString WhaleAiToolStore::defaultRoot()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/orcinus/ai/tools");
}

QString WhaleAiToolStore::root() const
{
    return m_root;
}

bool WhaleAiToolStore::isValidId(const QString &id)
{
    static const QRegularExpression pattern(QStringLiteral("^[a-z0-9][a-z0-9_-]{0,63}$"));
    return pattern.match(id).hasMatch();
}

QStringList WhaleAiToolStore::ids() const
{
    QStringList result;
    const QStringList folders = QDir(m_root).entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
    for (const QString &folder : folders) {
        if (tool(folder)) {
            result.append(folder);
        }
    }
    return result;
}

std::optional<WhaleAiTool> WhaleAiToolStore::tool(const QString &id, QString *error) const
{
    auto fail = [error](const QString &message) -> std::optional<WhaleAiTool> {
        if (error) {
            *error = message;
        }
        return std::nullopt;
    };
    if (!isValidId(id)) {
        return fail(QStringLiteral("A tool id (its folder name) has only lower case letters, digits, '-' and '_'."));
    }
    WhaleAiTool tool;
    tool.id = id;
    tool.folder = QDir(m_root).filePath(id);
    QFile file(QDir(tool.folder).filePath(ManifestName));
    if (!file.exists()) {
        return fail(QStringLiteral("%1 has no tool.json.").arg(tool.folder));
    }
    if (file.size() > MaxManifest || !file.open(QIODevice::ReadOnly)) {
        return fail(QStringLiteral("tool.json cannot be read or is too large."));
    }
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (!document.isObject()) {
        return fail(QStringLiteral("tool.json is not a JSON object: %1.").arg(parseError.errorString()));
    }
    const QJsonObject json = document.object();
    tool.name = json.value(QLatin1String("name")).toString().trimmed();
    if (tool.name.isEmpty() || tool.name.size() > MaxName) {
        return fail(QStringLiteral("tool.json needs a \"name\" of 1 to %1 characters.").arg(MaxName));
    }
    tool.icon = json.value(QLatin1String("icon")).toString();
    tool.description = json.value(QLatin1String("description")).toString();
    tool.entry = json.value(QLatin1String("entry")).toString(QStringLiteral("main.qml"));
    const QString entryPath = QDir::cleanPath(tool.entryPath());
    if (QDir::isAbsolutePath(tool.entry) || !entryPath.startsWith(QDir::cleanPath(tool.folder) + QLatin1Char('/'))
        || !entryPath.endsWith(QLatin1String(".qml"))) {
        return fail(QStringLiteral("\"entry\" must be a .qml file inside the tool's folder."));
    }
    if (!QFile::exists(entryPath)) {
        return fail(QStringLiteral("The entry %1 does not exist.").arg(tool.entry));
    }
    for (const QJsonValue &value : json.value(QLatin1String("writes")).toArray()) {
        tool.writes.append(value.toString());
    }
    tool.settings = json.value(QLatin1String("settings")).toObject();
    if (json.contains(QLatin1String("backend"))) {
        QString backendError;
        if (!WhaleAiToolBackend::parseCommand(json.value(QLatin1String("backend")), &backendError)) {
            return fail(backendError);
        }
        tool.backend = json.value(QLatin1String("backend")).toObject();
    }
    return tool;
}

QStringList WhaleAiToolStore::files(const QString &id) const
{
    QStringList result;
    if (!isValidId(id)) {
        return result;
    }
    const QDir folder(QDir(m_root).filePath(id));
    QDirIterator it(folder.path(), QDir::Files | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString path = it.next();
        const QString relative = folder.relativeFilePath(path);
        // Hidden files and folders (caches, editor files) are not part of the tool.
        if (relative.startsWith(QLatin1Char('.')) || relative.contains(QLatin1String("/."))) {
            continue;
        }
        result.append(relative);
    }
    result.sort();
    return result;
}

QString WhaleAiToolStore::fingerprint(const QString &id) const
{
    return fingerprint(id, true);
}

QString WhaleAiToolStore::backendFingerprint(const QString &id) const
{
    return fingerprint(id, false);
}

QString WhaleAiToolStore::fingerprint(const QString &id, bool withQml) const
{
    QCryptographicHash hash(QCryptographicHash::Sha256);
    const QDir folder(QDir(m_root).filePath(id));
    for (const QString &relative : files(id)) {
        if (!withQml && relative.endsWith(QLatin1String(".qml"))) {
            continue;
        }
        hash.addData(relative.toUtf8());
        hash.addData(QByteArrayView("\0", 1));
        QFile file(folder.filePath(relative));
        if (file.open(QIODevice::ReadOnly)) {
            hash.addData(&file);
        }
        hash.addData(QByteArrayView("\0", 1));
    }
    return QString::fromLatin1(hash.result().toHex());
}

KConfigGroup WhaleAiToolStore::group() const
{
    return KConfigGroup(m_config, QStringLiteral("AI Tools"));
}

QStringList WhaleAiToolStore::pinned() const
{
    return group().readEntry("Pinned", QStringList());
}

void WhaleAiToolStore::pin(const QString &id)
{
    KConfigGroup config = group();
    QStringList ids = pinned();
    if (!ids.contains(id)) {
        ids.append(id);
    }
    config.writeEntry("Pinned", ids);
    config.writeEntry(QStringLiteral("Trusted_%1").arg(id), fingerprint(id));
    Dolphin::syncConfig(config);
}

void WhaleAiToolStore::unpin(const QString &id)
{
    KConfigGroup config = group();
    QStringList ids = pinned();
    ids.removeAll(id);
    config.writeEntry("Pinned", ids);
    config.deleteEntry(QStringLiteral("Trusted_%1").arg(id));
    Dolphin::syncConfig(config);
}

bool WhaleAiToolStore::isTrusted(const QString &id) const
{
    const QString trusted = group().readEntry(QStringLiteral("Trusted_%1").arg(id), QString());
    return !trusted.isEmpty() && pinned().contains(id) && trusted == fingerprint(id);
}

bool WhaleAiToolStore::hasOpenTabs() const
{
    return group().hasKey("OpenTabs");
}

QStringList WhaleAiToolStore::openTabs() const
{
    return group().readEntry("OpenTabs", QStringList());
}

QString WhaleAiToolStore::currentTab() const
{
    return group().readEntry("CurrentTab", QString());
}

void WhaleAiToolStore::setOpenTabs(const QStringList &ids, const QString &current)
{
    KConfigGroup config = group();
    if (config.hasKey("OpenTabs") && openTabs() == ids && currentTab() == current) {
        return;
    }
    config.writeEntry("OpenTabs", ids);
    config.writeEntry("CurrentTab", current);
    Dolphin::syncConfig(config);
}

bool WhaleAiToolStore::isKeepHintDismissed(const QString &id) const
{
    return group().readEntry("KeepHintDismissed", QStringList()).contains(id);
}

void WhaleAiToolStore::dismissKeepHint(const QString &id)
{
    KConfigGroup config = group();
    QStringList ids = config.readEntry("KeepHintDismissed", QStringList());
    if (!ids.contains(id)) {
        ids.append(id);
        config.writeEntry("KeepHintDismissed", ids);
        Dolphin::syncConfig(config);
    }
}

void WhaleAiToolStore::resetKeepHint(const QString &id)
{
    KConfigGroup config = group();
    QStringList ids = config.readEntry("KeepHintDismissed", QStringList());
    if (ids.removeAll(id) > 0) {
        config.writeEntry("KeepHintDismissed", ids);
        Dolphin::syncConfig(config);
    }
}

void WhaleAiToolStore::allowBackend(const QString &id)
{
    KConfigGroup config = group();
    config.writeEntry(QStringLiteral("BackendAllowed_%1").arg(id), backendFingerprint(id));
    Dolphin::syncConfig(config);
}

bool WhaleAiToolStore::isBackendAllowed(const QString &id) const
{
    if (isTrusted(id)) {
        return true;
    }
    const QString allowed = group().readEntry(QStringLiteral("BackendAllowed_%1").arg(id), QString());
    return !allowed.isEmpty() && allowed == backendFingerprint(id);
}

KConfigGroup WhaleAiToolStore::settingsGroup(const QString &id) const
{
    return KConfigGroup(m_config, QStringLiteral("AI Tool %1").arg(id));
}

QStringList WhaleAiToolStore::exampleRoots()
{
    return QStandardPaths::locateAll(QStandardPaths::GenericDataLocation, QStringLiteral("orcinus/ai/example-tools"), QStandardPaths::LocateDirectory);
}

QList<WhaleAiTool> WhaleAiToolStore::examples(const QStringList &roots) const
{
    QList<WhaleAiTool> result;
    QStringList seen;
    for (const QString &root : roots) {
        const WhaleAiToolStore store(root, m_config);
        for (const QString &id : store.ids()) {
            if (seen.contains(id)) {
                continue;
            }
            // Read again: the manifest may have changed since ids().
            if (const auto example = store.tool(id)) {
                seen.append(id);
                result.append(*example);
            }
        }
    }
    std::sort(result.begin(), result.end(), [](const WhaleAiTool &a, const WhaleAiTool &b) {
        return a.name.localeAwareCompare(b.name) < 0;
    });
    return result;
}

QString WhaleAiToolStore::addExample(const WhaleAiTool &example) const
{
    const QString target = QDir(m_root).filePath(example.id);
    if (QFileInfo::exists(target)) {
        return QString();
    }
    const QDir source(example.folder);
    QDirIterator it(example.folder, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString file = it.next();
        const QString relative = source.relativeFilePath(file);
        const QString copy = QDir(target).filePath(relative);
        if (!QDir().mkpath(QFileInfo(copy).path()) || !QFile::copy(file, copy)) {
            QDir(target).removeRecursively();
            return QStringLiteral("%1 could not be copied to %2.").arg(file, copy);
        }
        // Installed files are read-only; the copy is the user's to change.
        QFile::setPermissions(copy, QFile::permissions(copy) | QFileDevice::WriteOwner);
    }
    return QString();
}
