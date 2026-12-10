/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "views/copynametemplate.h"
#include "dolphin_generalsettings.h"
#include "testdir.h"
#include "testenvironment.h"

#include <QScopeGuard>
#include <QSet>
#include <QTest>

// Whale: issue #31
class CopyNameTemplateTest : public QObject
{
    Q_OBJECT

public:
    static void initMain()
    {
        TestEnvironment::isolate();
    }

private Q_SLOTS:
    void testFirstFreeName_data();
    void testFirstFreeName();
    void testValidation_data();
    void testValidation();
    void testTheDefaultTemplate();
    void testAFreeNameInAFolder();
};

void CopyNameTemplateTest::testFirstFreeName_data()
{
    QTest::addColumn<QString>("nameTemplate");
    QTest::addColumn<bool>("afterName");
    QTest::addColumn<QString>("fileName");
    QTest::addColumn<bool>("isDir");
    QTest::addColumn<QStringList>("taken");
    QTest::addColumn<QString>("expected");

    QTest::newRow("counter from 1") << QStringLiteral(" Copy(#)") << false << QStringLiteral("photo.jpg") << false << QStringList()
                                    << QStringLiteral("photo Copy(1).jpg");
    QTest::newRow("first free number") << QStringLiteral(" Copy(#)") << false << QStringLiteral("photo.jpg") << false
                                       << QStringList{QStringLiteral("photo Copy(1).jpg"), QStringLiteral("photo Copy(2).jpg")}
                                       << QStringLiteral("photo Copy(3).jpg");
    QTest::newRow("padded") << QStringLiteral("_####") << false << QStringLiteral("photo.jpg") << false << QStringList() << QStringLiteral("photo_0001.jpg");
    QTest::newRow("padding grows past its width") << QStringLiteral("_#") << false << QStringLiteral("a.txt") << false
                                                  << QStringList{QStringLiteral("a_1.txt"),
                                                                 QStringLiteral("a_2.txt"),
                                                                 QStringLiteral("a_3.txt"),
                                                                 QStringLiteral("a_4.txt"),
                                                                 QStringLiteral("a_5.txt"),
                                                                 QStringLiteral("a_6.txt"),
                                                                 QStringLiteral("a_7.txt"),
                                                                 QStringLiteral("a_8.txt"),
                                                                 QStringLiteral("a_9.txt")}
                                                  << QStringLiteral("a_10.txt");
    QTest::newRow("after the whole name") << QStringLiteral(".bak####") << true << QStringLiteral("photo.jpg") << false << QStringList()
                                          << QStringLiteral("photo.jpg.bak0001");
    QTest::newRow("double extension stays") << QStringLiteral("_#") << false << QStringLiteral("archive.tar.gz") << false << QStringList()
                                            << QStringLiteral("archive_1.tar.gz");
    QTest::newRow("extension keeps its case") << QStringLiteral("_#") << false << QStringLiteral("IMG.JPG") << false << QStringList()
                                              << QStringLiteral("IMG_1.JPG");
    QTest::newRow("no extension") << QStringLiteral("_#") << false << QStringLiteral("README") << false << QStringList() << QStringLiteral("README_1");
    QTest::newRow("folders have no extension") << QStringLiteral("_#") << false << QStringLiteral("photos.jpg") << true << QStringList()
                                               << QStringLiteral("photos.jpg_1");
    QTest::newRow("hidden file") << QStringLiteral("_#") << false << QStringLiteral(".bashrc") << false << QStringList() << QStringLiteral(".bashrc_1");
    QTest::newRow("no counter, free") << QStringLiteral(" copy") << false << QStringLiteral("photo.jpg") << false << QStringList()
                                      << QStringLiteral("photo copy.jpg");
    QTest::newRow("no counter, taken") << QStringLiteral(" copy") << false << QStringLiteral("photo.jpg") << false
                                       << QStringList{QStringLiteral("photo copy.jpg")} << QStringLiteral("photo copy (2).jpg");
    QTest::newRow("no counter, taken twice") << QStringLiteral(".bak") << true << QStringLiteral("notes.txt") << false
                                             << QStringList{QStringLiteral("notes.txt.bak"), QStringLiteral("notes.txt.bak (2)")}
                                             << QStringLiteral("notes.txt.bak (3)");
}

void CopyNameTemplateTest::testFirstFreeName()
{
    QFETCH(QString, nameTemplate);
    QFETCH(bool, afterName);
    QFETCH(QString, fileName);
    QFETCH(bool, isDir);
    QFETCH(QStringList, taken);
    QFETCH(QString, expected);

    const CopyNameTemplate copyName(nameTemplate, afterName ? CopyNameTemplate::Position::AfterName : CopyNameTemplate::Position::BeforeExtension);
    QVERIFY(copyName.isValid());
    const QSet<QString> takenNames(taken.cbegin(), taken.cend());
    QCOMPARE(copyName.freeName(fileName,
                               isDir,
                               [&](const QString &name) {
                                   return takenNames.contains(name);
                               }),
             expected);
}

void CopyNameTemplateTest::testValidation_data()
{
    QTest::addColumn<QString>("nameTemplate");
    QTest::addColumn<bool>("valid");

    QTest::newRow("empty") << QString() << false;
    QTest::newRow("slash") << QStringLiteral("/#") << false;
    QTest::newRow("two counters") << QStringLiteral("_#_#") << false;
    QTest::newRow("one counter") << QStringLiteral(" (###)") << true;
    QTest::newRow("no counter") << QStringLiteral(" copy") << true;
}

void CopyNameTemplateTest::testValidation()
{
    QFETCH(QString, nameTemplate);
    QFETCH(bool, valid);
    QCOMPARE(CopyNameTemplate::validationError(nameTemplate).isEmpty(), valid);
}

void CopyNameTemplateTest::testTheDefaultTemplate()
{
    // The leading space of the default must survive KConfigXT.
    GeneralSettings::self()->useDefaults(true);
    auto restore = qScopeGuard([] {
        GeneralSettings::self()->useDefaults(false);
    });
    QVERIFY(!GeneralSettings::pasteRenameAutomatically());
    QCOMPARE(GeneralSettings::pasteRenameTemplate(), QStringLiteral(" (#)"));
    QCOMPARE(CopyNameTemplate::fromSettings().nameFor(QStringLiteral("photo.jpg"), false, 1), QStringLiteral("photo (1).jpg"));
}

void CopyNameTemplateTest::testAFreeNameInAFolder()
{
    TestDir dir;
    dir.createFile(QStringLiteral("a.txt"));
    dir.createFile(QStringLiteral("a_1.txt"));
    const CopyNameTemplate copyName(QStringLiteral("_#"), CopyNameTemplate::Position::BeforeExtension);
    const QString first = copyName.freeNameInFolder(dir.path() + QStringLiteral("/a.txt"), false);
    QCOMPARE(first, dir.path() + QStringLiteral("/a_2.txt"));
    // A copy that is about to be made counts as taken.
    QCOMPARE(copyName.freeNameInFolder(dir.path() + QStringLiteral("/a.txt"), false, {first}), dir.path() + QStringLiteral("/a_3.txt"));
}

QTEST_GUILESS_MAIN(CopyNameTemplateTest)

#include "copynametemplatetest.moc"
