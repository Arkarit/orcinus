/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "orcinus/aitool.h"

#include <algorithm>

namespace Orcinus
{
class AiToolInfoData : public QSharedData
{
public:
    QString id;
    QString title;
    QString description;
    AiToolInfo::Kind kind = AiToolInfo::Kind::Read;
    QJsonObject properties;
    QStringList required;
    AiToolInfo::Permission defaultPermission = AiToolInfo::Permission::Allowed;
};

AiToolInfo::AiToolInfo(const QString &id, const QString &title, const QString &description, Kind kind)
    : d(new AiToolInfoData)
{
    d->id = id;
    d->title = title;
    d->description = description;
    d->kind = kind;
    d->defaultPermission = defaultPermission(kind);
}

AiToolInfo::AiToolInfo(const AiToolInfo &other) = default;
AiToolInfo &AiToolInfo::operator=(const AiToolInfo &other) = default;
AiToolInfo::~AiToolInfo() = default;

QString AiToolInfo::id() const
{
    return d->id;
}

QString AiToolInfo::title() const
{
    return d->title;
}

QString AiToolInfo::description() const
{
    return d->description;
}

AiToolInfo::Kind AiToolInfo::kind() const
{
    return d->kind;
}

QJsonObject AiToolInfo::properties() const
{
    return d->properties;
}

void AiToolInfo::setProperties(const QJsonObject &properties)
{
    d->properties = properties;
}

QStringList AiToolInfo::required() const
{
    return d->required;
}

void AiToolInfo::setRequired(const QStringList &required)
{
    d->required = required;
}

AiToolInfo::Permission AiToolInfo::defaultPermission() const
{
    // Never less strict than the kind (the enum is ordered from lax to strict).
    return std::max(d->defaultPermission, defaultPermission(d->kind));
}

void AiToolInfo::setDefaultPermission(Permission permission)
{
    d->defaultPermission = permission;
}

AiToolInfo::Permission AiToolInfo::defaultPermission(Kind kind)
{
    return kind == Kind::Read ? Permission::Allowed : Permission::Ask;
}

class AiToolCallPrivate
{
public:
    QString toolId;
    QJsonObject arguments;
    bool done = false;
};

AiToolCall::AiToolCall(const QString &toolId, const QJsonObject &arguments, QObject *parent)
    : QObject(parent)
    , d(new AiToolCallPrivate{toolId, arguments})
{
}

AiToolCall::~AiToolCall() = default;

QString AiToolCall::toolId() const
{
    return d->toolId;
}

QJsonObject AiToolCall::arguments() const
{
    return d->arguments;
}

bool AiToolCall::isDone() const
{
    return d->done;
}

void AiToolCall::finish(const QJsonObject &result, const QString &notice)
{
    if (d->done) {
        return;
    }
    d->done = true;
    Q_EMIT done(result, false, notice);
}

void AiToolCall::fail(const QString &message)
{
    if (d->done) {
        return;
    }
    d->done = true;
    Q_EMIT done(QJsonObject{{QStringLiteral("error"), message.isEmpty() ? QStringLiteral("It did not work.") : message}}, true, QString());
}

void AiToolCall::cancel()
{
    if (d->done) {
        return;
    }
    d->done = true;
    Q_EMIT cancelled();
}

}

#include "moc_aitool.cpp"
