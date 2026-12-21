/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

// The value classes of the AI tools of plugins (#35, P4a): default permissions and the one
// answer of a call.

#include "orcinus/aitool.h"

#include <QSignalSpy>
#include <QTest>

using Orcinus::AiToolCall;
using Orcinus::AiToolInfo;

class OrcinusAiToolTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void defaultPermissions();
    void oneAnswer();
    void cancel();
};

void OrcinusAiToolTest::defaultPermissions()
{
    using P = AiToolInfo::Permission;
    using K = AiToolInfo::Kind;
    QCOMPARE(AiToolInfo(QStringLiteral("status"), QStringLiteral("Status"), {}, K::Read).defaultPermission(), P::Allowed);
    QCOMPARE(AiToolInfo(QStringLiteral("commit"), QStringLiteral("Commit"), {}, K::LocalChange).defaultPermission(), P::Ask);
    QCOMPARE(AiToolInfo(QStringLiteral("push"), QStringLiteral("Push"), {}, K::Remote).defaultPermission(), P::Ask);

    // Stricter is taken, laxer is not.
    AiToolInfo push(QStringLiteral("force_push"), QStringLiteral("Force Push"), {}, K::Remote);
    push.setDefaultPermission(P::Denied);
    QCOMPARE(push.defaultPermission(), P::Denied);
    push.setDefaultPermission(P::Allowed);
    QCOMPARE(push.defaultPermission(), P::Ask);
    AiToolInfo status(QStringLiteral("status"), QStringLiteral("Status"), {}, K::Read);
    status.setDefaultPermission(P::Ask);
    QCOMPARE(status.defaultPermission(), P::Ask);

    // A copy is independent.
    AiToolInfo copy = status;
    copy.setRequired({QStringLiteral("path")});
    QVERIFY(status.required().isEmpty());
    QCOMPARE(copy.required(), QStringList{QStringLiteral("path")});
}

void OrcinusAiToolTest::oneAnswer()
{
    AiToolCall call(QStringLiteral("status"), {{QStringLiteral("path"), QStringLiteral("/tmp")}});
    QCOMPARE(call.toolId(), QStringLiteral("status"));
    QCOMPARE(call.arguments().value(QLatin1String("path")).toString(), QStringLiteral("/tmp"));
    QSignalSpy done(&call, &AiToolCall::done);
    QVERIFY(!call.isDone());
    call.finish({{QStringLiteral("clean"), true}}, QStringLiteral("Checked"));
    QVERIFY(call.isDone());
    call.fail(QStringLiteral("too late"));
    call.cancel();
    QCOMPARE(done.count(), 1);
    QCOMPARE(done.first().at(0).toJsonObject().value(QLatin1String("clean")), QJsonValue(true));
    QCOMPARE(done.first().at(1).toBool(), false);
    QCOMPARE(done.first().at(2).toString(), QStringLiteral("Checked"));

    AiToolCall failing(QStringLiteral("status"), {});
    QSignalSpy failed(&failing, &AiToolCall::done);
    failing.fail(QString());
    QCOMPARE(failed.count(), 1);
    QVERIFY(failed.first().at(1).toBool());
    QVERIFY(!failed.first().at(0).toJsonObject().value(QLatin1String("error")).toString().isEmpty());
}

void OrcinusAiToolTest::cancel()
{
    AiToolCall call(QStringLiteral("push"), {});
    QSignalSpy cancelled(&call, &AiToolCall::cancelled);
    QSignalSpy done(&call, &AiToolCall::done);
    call.cancel();
    QVERIFY(call.isDone());
    call.finish({});
    QCOMPARE(cancelled.count(), 1);
    QCOMPARE(done.count(), 0);
}

QTEST_GUILESS_MAIN(OrcinusAiToolTest)

#include "orcinusaitooltest.moc"
