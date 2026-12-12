/*
 * SPDX-FileCopyrightText: 2026 Méven Car <meven@kde.org>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "kitemviews/kfileitemmodelrolesupdater.h"
#include "dolphin_contentdisplaysettings.h"
#include "kitemviews/kfileitemmodel.h"
#include "kitemviews/previewmemorycache.h"
#include "testdir.h"

#include <KIO/CopyJob>
#include <KIO/PreviewJob>
#include <KSambaShare>

#include <QImage>
#include <QScopeGuard>
#include <QTimer>

#include <QSignalSpy>
#include <QTest>

#ifndef Q_OS_WIN
#include <sys/stat.h>
#endif

#include "kitemviews/private/kdirectorycontentscounterworker.h"
#include "testenvironment.h"

class KFileItemModelRolesUpdaterTest : public QObject
{
    Q_OBJECT

public:
    static void initMain()
    {
        TestEnvironment::isolate();
    }

private Q_SLOTS:
    void testSharesChangedUpdatesOverlays();
    void testDirectoryContentsCounterWorkerDoesNotChangeCwd();
    void testItemChangedWhilePausedGetsAPreview();
    void testOverlaysChangedKeepsThePreview();
    void testDirectoryContentsCounterWorkerTotals_data();
    void testDirectoryContentsCounterWorkerTotals();
    void testDirectoryContentsCounterWorkerMissingFolder();
    void testAFileThatKeepsChangingGetsItsPreviewOnceItIsQuiet();
    void testFolderItemCountFollowsHiddenFiles_data();
    void testFolderItemCountFollowsHiddenFiles();
    void testANonEmptyFolderWithoutPreviewIsFilledAtSmallSizes();
    void testFolderPreviewsCanBeSkippedForSmallIcons();
    void testAFilledFolderDoesNotFlickerWhenItChanges();
    void testPreviewsInMemoryAreAppliedAtOnce();
    void testPreviewMemoryCacheValidity();
    void testReceivedPreviewsAreShownTogether();
};

void KFileItemModelRolesUpdaterTest::testSharesChangedUpdatesOverlays()
{
#ifdef Q_OS_WIN
    QSKIP("KFileItem::overlays() does not look at the samba shares on Windows");
#endif
    TestDir testDir;
    testDir.createDir(QStringLiteral("folder"));

    KFileItemModel model;
    KFileItemModelRolesUpdater updater(&model);
    updater.setRoles({"text", "type"});
    QSignalSpy loadingCompletedSpy(&model, &KFileItemModel::directoryLoadingCompleted);
    model.loadDirectory(testDir.url());
    QVERIFY(loadingCompletedSpy.wait());
    QCOMPARE(model.count(), 1);
    updater.setVisibleIndexRange(0, 1);
    // rolesData() resolved the folder, which connects to KSambaShare.
    QTRY_VERIFY(model.data(0).contains("type"));

    // An overlay that KSambaShare no longer reports, written without the updater seeing it.
    SmallHash data = model.data(0);
    data.insert("iconOverlays", QStringList{QStringLiteral("emblem-shared")});
    model.blockSignals(true);
    model.setData(0, data);
    model.blockSignals(false);

    KSambaShare *const shares = KSambaShare::instance();
    Q_EMIT shares->changed();
    QTRY_VERIFY(!model.data(0).value("iconOverlays").toStringList().contains(QStringLiteral("emblem-shared")));
}

void KFileItemModelRolesUpdaterTest::testAFileThatKeepsChangingGetsItsPreviewOnceItIsQuiet()
{
#ifdef Q_OS_WIN
    QSKIP("QFileSystemWatcher cannot watch temp directories on Windows CI (access denied).");
#endif
    // A file that is being downloaded changes about every 500 ms. Its preview used to be
    // generated again for each change, which kept a worker busy for the whole download. Another
    // file that changes once in the meantime still gets its preview at once.
    TestDir testDir;
    testDir.createFile(QStringLiteral("growing.txt"), "start\n");
    testDir.createFile(QStringLiteral("other.txt"), "other\n");

    KFileItemModel model;
    model.setRoles({"text", "size"});
    KFileItemModelRolesUpdater updater(&model);
    updater.setEnabledPlugins(KIO::PreviewJob::availablePlugins());
    updater.setIconSize(QSize(128, 128));
    updater.setPreviewsShown(true);
    QSignalSpy loadingCompletedSpy(&model, &KFileItemModel::directoryLoadingCompleted);
    model.loadDirectory(testDir.url());
    QVERIFY(loadingCompletedSpy.wait());
    QCOMPARE(model.count(), 2);
    updater.setVisibleIndexRange(0, model.count());
    QTRY_VERIFY(model.data(model.index(QUrl::fromLocalFile(testDir.path() + QStringLiteral("/growing.txt")))).contains("iconPixmap"));
    QTRY_VERIFY(model.data(model.index(QUrl::fromLocalFile(testDir.path() + QStringLiteral("/other.txt")))).contains("iconPixmap"));

    QHash<QString, int> previews;
    QHash<QString, int> sizeReports;
    connect(&model, &KFileItemModel::itemsChanged, this, [&](const KItemRangeList &ranges, const QSet<QByteArray> &roles) {
        for (const KItemRange &range : ranges) {
            for (int i = range.index; i < range.index + range.count; ++i) {
                if (roles.contains("iconPixmap")) {
                    ++previews[model.fileItem(i).name()];
                }
                if (roles.contains("size")) {
                    ++sizeReports[model.fileItem(i).name()];
                }
            }
        }
    });

    QFile growing(testDir.path() + QStringLiteral("/growing.txt"));
    QVERIFY(growing.open(QIODevice::Append));
    QTimer writer;
    writer.setInterval(100);
    connect(&writer, &QTimer::timeout, this, [&growing]() {
        growing.write("more data\n");
        growing.flush();
    });
    writer.start();
    QTRY_VERIFY_WITH_TIMEOUT(sizeReports.value(QStringLiteral("growing.txt")) >= 3, 10000);

    QFile other(testDir.path() + QStringLiteral("/other.txt"));
    QVERIFY(other.open(QIODevice::Append));
    other.write("changed once\n");
    other.close();
    QTRY_COMPARE_WITH_TIMEOUT(previews.value(QStringLiteral("other.txt")), 1, 1500);

    const int reportsBefore = sizeReports.value(QStringLiteral("growing.txt"));
    QTRY_VERIFY_WITH_TIMEOUT(sizeReports.value(QStringLiteral("growing.txt")) >= reportsBefore + 3, 10000);
    writer.stop();
    // The first change is resolved at once, the others wait until the file is quiet.
    QVERIFY2(previews.value(QStringLiteral("growing.txt")) <= 1, qPrintable(QString::number(previews.value(QStringLiteral("growing.txt")))));
    const int whileWriting = previews.value(QStringLiteral("growing.txt"));
    QTRY_COMPARE_WITH_TIMEOUT(previews.value(QStringLiteral("growing.txt")), whileWriting + 1, 5000);
}

void KFileItemModelRolesUpdaterTest::testFolderItemCountFollowsHiddenFiles_data()
{
    QTest::addColumn<bool>("showHiddenFiles");
    QTest::addColumn<int>("expectedCount");

    QTest::newRow("hidden files shown") << true << 3;
    QTest::newRow("hidden files not shown") << false << 1;
}

void KFileItemModelRolesUpdaterTest::testFolderItemCountFollowsHiddenFiles()
{
    // With "Show number of items", a folder shows how many items it holds. The hidden items
    // count only when the view shows hidden files, see BUG 528198.
    QFETCH(bool, showHiddenFiles);
    QFETCH(int, expectedCount);

    const auto previousMode = ContentDisplaySettings::directorySizeMode();
    ContentDisplaySettings::setDirectorySizeMode(ContentDisplaySettings::EnumDirectorySizeMode::ContentCount);
    const auto restoreMode = qScopeGuard([previousMode] {
        ContentDisplaySettings::setDirectorySizeMode(previousMode);
    });

    TestDir testDir;
    testDir.createFile(QStringLiteral("folder/visible.txt"));
    testDir.createFile(QStringLiteral("folder/.hidden.txt"));
    testDir.createDir(QStringLiteral("folder/.hiddenfolder"));

    KFileItemModel model;
    model.setShowHiddenFiles(showHiddenFiles);
    KFileItemModelRolesUpdater updater(&model);
    updater.setRoles({"text", "size"});
    QSignalSpy loadingCompletedSpy(&model, &KFileItemModel::directoryLoadingCompleted);
    model.loadDirectory(testDir.url());
    QVERIFY(loadingCompletedSpy.wait());
    QCOMPARE(model.count(), 1);
    updater.setVisibleIndexRange(0, 1);

    QTRY_COMPARE(model.data(0).value("count").toInt(), expectedCount);
}

void KFileItemModelRolesUpdaterTest::testDirectoryContentsCounterWorkerDoesNotChangeCwd()
{
#ifdef Q_OS_WIN
    QSKIP("the walker is not used on Windows");
#endif
    TestDir testDir;
    testDir.createDir(QStringLiteral("dir1/dir2/dir3"));
    testDir.createFile(QStringLiteral("dir1/dir2/dir3/file1.txt"), "content1");
    testDir.createFile(QStringLiteral("dir1/file2.txt"), "content2");

    const QString initialCwd = QDir::currentPath();

    KDirectoryContentsCounterWorker worker;
    QSignalSpy resultSpy(&worker, &KDirectoryContentsCounterWorker::result);
    QSignalSpy intermediateSpy(&worker, &KDirectoryContentsCounterWorker::intermediateResult);

    QString intermediateCwd;
    connect(&worker, &KDirectoryContentsCounterWorker::intermediateResult, this, [&intermediateCwd]() {
        intermediateCwd = QDir::currentPath();
    });

    worker.countDirectoryContents(testDir.url().toLocalFile(), KDirectoryContentsCounterWorker::NoOptions, 10);

    QCOMPARE(resultSpy.count(), 1);
    const QList<QVariant> arguments = resultSpy.takeFirst();
    QCOMPARE(arguments.at(1).toInt(), 1); // 1 item directly inside testDir (dir1)
    if (!intermediateCwd.isEmpty()) {
        QCOMPARE(intermediateCwd, initialCwd);
    }
    QCOMPARE(QDir::currentPath(), initialCwd);
}

// An item that changes while the updater is paused, e.g. a file renamed while the view scrolls
// to it, gets its roles and its preview again once the updater goes on, also when all items had
// been resolved before. Otherwise a preview that failed for the old name is never replaced.
void KFileItemModelRolesUpdaterTest::testItemChangedWhilePausedGetsAPreview()
{
    TestDir testDir;
    QImage image(64, 64, QImage::Format_RGB32);
    image.fill(Qt::red);
    QVERIFY(image.save(testDir.path() + QStringLiteral("/a.png")));

    KFileItemModel model;
    KFileItemModelRolesUpdater updater(&model);
    updater.setPreviewsShown(true);
    updater.setIconSize(QSize(128, 128));
    QSignalSpy loadingCompletedSpy(&model, &KFileItemModel::directoryLoadingCompleted);
    model.loadDirectory(testDir.url());
    QVERIFY(loadingCompletedSpy.wait());
    QCOMPARE(model.count(), 1);
    QSignalSpy previewSpy(&updater, &KFileItemModelRolesUpdater::previewJobFinished);
    updater.setVisibleIndexRange(0, 1);
    QTRY_VERIFY(!model.data(0).value("iconPixmap").value<QPixmap>().isNull());
    // All items are resolved now.
    QTRY_COMPARE(updater.m_finishedItems.count(), model.count());

    updater.setPaused(true);
    const QUrl renamedUrl = QUrl::fromLocalFile(testDir.path() + QStringLiteral("/b.png"));
    KIO::CopyJob *job = KIO::moveAs(model.fileItem(0).url(), renamedUrl, KIO::HideProgressInfo);
    QVERIFY(job->exec());
    QTRY_VERIFY(model.index(renamedUrl) >= 0);
    // Changes noticed while paused are resolved once the updater goes on.
    QTRY_VERIFY(updater.m_changedItems.contains(model.fileItem(0)));

    previewSpy.clear();
    updater.setPaused(false);
    QVERIFY(previewSpy.wait());
    QCOMPARE(model.fileItem(0).name(), QStringLiteral("b.png"));
    QVERIFY(!model.data(0).value("iconPixmap").value<QPixmap>().isNull());
}

// Overlays that change, e.g. reported by a version control plugin, are written without the
// preview being made again: the updater does not take its own change for a change of the file.
void KFileItemModelRolesUpdaterTest::testOverlaysChangedKeepsThePreview()
{
    TestDir testDir;
    QImage image(64, 64, QImage::Format_RGB32);
    image.fill(Qt::red);
    QVERIFY(image.save(testDir.path() + QStringLiteral("/a.png")));

    KFileItemModel model;
    KFileItemModelRolesUpdater updater(&model);
    updater.setPreviewsShown(true);
    updater.setIconSize(QSize(128, 128));
    QSignalSpy loadingCompletedSpy(&model, &KFileItemModel::directoryLoadingCompleted);
    model.loadDirectory(testDir.url());
    QVERIFY(loadingCompletedSpy.wait());
    updater.setVisibleIndexRange(0, 1);
    QTRY_VERIFY(!model.data(0).value("iconPixmap").value<QPixmap>().isNull());
    QTRY_COMPARE(updater.m_finishedItems.count(), model.count());
    QTRY_VERIFY(!updater.m_previewJob);

    QSignalSpy itemsChangedSpy(&model, &KFileItemModel::itemsChanged);
    updater.slotOverlaysChanged(model.fileItem(0).url(), {});
    QCOMPARE(itemsChangedSpy.count(), 1);
    QVERIFY(updater.m_changedItems.isEmpty());
    QVERIFY(updater.m_recentlyChangedItems.isEmpty());
    QVERIFY(!updater.m_previewJob);
    QVERIFY(!model.data(0).value("iconPixmap").value<QPixmap>().isNull());
}

void KFileItemModelRolesUpdaterTest::testDirectoryContentsCounterWorkerTotals_data()
{
    QTest::addColumn<bool>("countHiddenFiles");
    QTest::addColumn<int>("maxRecursiveLevel");
    QTest::addColumn<int>("expectedCount");
    QTest::addColumn<QStringList>("sizedFiles");

    // a, .git, link, top.txt and empty are visible, .hidden and .hiddenfile are not
    const QStringList visible{QStringLiteral("a/f1"),
                              QStringLiteral("a/b/f2"),
                              QStringLiteral("a/b/c/f3"),
                              QStringLiteral(".git/f5"),
                              QStringLiteral("top.txt")};
    QTest::newRow("visible only") << false << 10 << 5 << visible;
    QTest::newRow("hidden too") << true << 10 << 7 << (visible + QStringList{QStringLiteral(".hidden/f4"), QStringLiteral(".hiddenfile")});
    // a and .git are entered, a/b is not
    QTest::newRow("one level") << false << 1 << 5 << QStringList{QStringLiteral("a/f1"), QStringLiteral(".git/f5"), QStringLiteral("top.txt")};
}

void KFileItemModelRolesUpdaterTest::testDirectoryContentsCounterWorkerTotals()
{
#ifdef Q_OS_WIN
    QSKIP("the walker is not used on Windows");
#else
    QFETCH(bool, countHiddenFiles);
    QFETCH(int, maxRecursiveLevel);
    QFETCH(int, expectedCount);
    QFETCH(QStringList, sizedFiles);

    TestDir testDir;
    testDir.createFile(QStringLiteral("a/f1"), QByteArray(100, 'x'));
    testDir.createFile(QStringLiteral("a/b/f2"), QByteArray(200, 'x'));
    testDir.createFile(QStringLiteral("a/b/c/f3"), QByteArray(300, 'x'));
    testDir.createFile(QStringLiteral(".hidden/f4"), QByteArray(400, 'x'));
    testDir.createFile(QStringLiteral(".hiddenfile"), QByteArray(50, 'x'));
    testDir.createFile(QStringLiteral(".git/f5"), QByteArray(60, 'x'));
    testDir.createFile(QStringLiteral("top.txt"), QByteArray(10, 'x'));
    testDir.createFile(QStringLiteral("empty"), QByteArray());
    // a symlink is counted, its target is not added to the size
    QVERIFY(QFile::link(testDir.path() + QStringLiteral("/a/f1"), testDir.path() + QStringLiteral("/link")));

    // The size adds the files that use disk blocks. Some file systems, such as ZFS, report no
    // blocks for a file that was just written, so the expected size follows what lstat reports.
    long long expectedSize = 0;
    for (const QString &file : std::as_const(sizedFiles)) {
        struct stat st;
        QCOMPARE(::lstat(QFile::encodeName(testDir.path() + QLatin1Char('/') + file).constData(), &st), 0);
        if (st.st_blocks > 0) {
            expectedSize += st.st_size;
        }
    }

    KDirectoryContentsCounterWorker worker;
    QSignalSpy resultSpy(&worker, &KDirectoryContentsCounterWorker::result);
    const auto options = countHiddenFiles ? KDirectoryContentsCounterWorker::CountHiddenFiles : KDirectoryContentsCounterWorker::NoOptions;
    worker.countDirectoryContents(testDir.path(), options, maxRecursiveLevel);

    QCOMPARE(resultSpy.count(), 1);
    const QList<QVariant> arguments = resultSpy.takeFirst();
    QCOMPARE(arguments.at(1).toInt(), expectedCount);
    QCOMPARE(arguments.at(2).toLongLong(), expectedSize);
#endif
}

void KFileItemModelRolesUpdaterTest::testDirectoryContentsCounterWorkerMissingFolder()
{
#ifdef Q_OS_WIN
    QSKIP("the walker is not used on Windows");
#endif
    TestDir testDir;
    KDirectoryContentsCounterWorker worker;
    QSignalSpy resultSpy(&worker, &KDirectoryContentsCounterWorker::result);
    worker.countDirectoryContents(testDir.path() + QStringLiteral("/missing"), KDirectoryContentsCounterWorker::NoOptions, 10);

    QCOMPARE(resultSpy.count(), 1);
    const QList<QVariant> arguments = resultSpy.takeFirst();
    QCOMPARE(arguments.at(1).toInt(), -1);
    QCOMPARE(arguments.at(2).toLongLong(), -1LL);
}

// Whale: issue #33. At 16 px the theme's folder icon is an outline, a folder preview is filled.
// A non-empty folder whose preview fails gets the filled look too; an empty one keeps the outline.
void KFileItemModelRolesUpdaterTest::testANonEmptyFolderWithoutPreviewIsFilledAtSmallSizes()
{
    if (!KIO::PreviewJob::availablePlugins().contains(QLatin1String("directorythumbnail"))) {
        QSKIP("The folder thumbnailer of kio-extras is not installed.");
    }
    TestDir testDir;
    testDir.createDir(QStringLiteral("empty"));
    testDir.createFile(QStringLiteral("data/blob.unknownextension"), QByteArray("\x01\x02\x03"));
    testDir.createFile(QStringLiteral("hidden-only/.hidden"), "x");

    KFileItemModel model;
    KFileItemModelRolesUpdater updater(&model);
    // Only the folder thumbnailer: none of the files inside has a preview, so the folder's fails.
    updater.setEnabledPlugins({QStringLiteral("directorythumbnail")});
    updater.setIconSize(QSize(16, 16));
    updater.setPreviewsShown(true);
    QSignalSpy loadingCompletedSpy(&model, &KFileItemModel::directoryLoadingCompleted);
    model.loadDirectory(testDir.url());
    QVERIFY(loadingCompletedSpy.wait());
    QCOMPARE(model.count(), 3);
    updater.setVisibleIndexRange(0, model.count());

    const auto pixmapOf = [&](const QString &name) {
        return model.data(model.index(QUrl::fromLocalFile(testDir.path() + QLatin1Char('/') + name))).value("iconPixmap").value<QPixmap>();
    };
    QTRY_VERIFY_WITH_TIMEOUT(!pixmapOf(QStringLiteral("data")).isNull(), 10000);
    QTRY_VERIFY_WITH_TIMEOUT(!pixmapOf(QStringLiteral("hidden-only")).isNull(), 10000);
    QTRY_COMPARE(updater.m_finishedItems.count(), model.count());
    QTest::qWait(200); // UNAVOIDABLE: the check of the empty folder runs in a worker thread
    QVERIFY(pixmapOf(QStringLiteral("empty")).isNull());
    QCOMPARE(pixmapOf(QStringLiteral("data")).deviceIndependentSize().toSize(), QSize(16, 16));
}

// Whale: issue #37. With the option on, the folder thumbnailer is left out of the preview job at
// 16 and 22 px only; folders then fail and get the filled icon of #33 if they are not empty.
void KFileItemModelRolesUpdaterTest::testFolderPreviewsCanBeSkippedForSmallIcons()
{
    const QString folderPlugin = QStringLiteral("directorythumbnail");
    const QString imagePlugin = QStringLiteral("imagethumbnail");

    KFileItemModel model;
    KFileItemModelRolesUpdater updater(&model);
    updater.setEnabledPlugins({folderPlugin, imagePlugin});
    QVERIFY(!updater.skipFolderPreviewsForSmallIcons());

    updater.setIconSize(QSize(16, 16));
    QCOMPARE(updater.previewJobPlugins(), QStringList({folderPlugin, imagePlugin}));

    updater.setSkipFolderPreviewsForSmallIcons(true);
    QCOMPARE(updater.previewJobPlugins(), QStringList({imagePlugin}));
    updater.setIconSize(QSize(22, 22));
    QCOMPARE(updater.previewJobPlugins(), QStringList({imagePlugin}));
    updater.setIconSize(QSize(32, 32));
    QCOMPARE(updater.previewJobPlugins(), QStringList({folderPlugin, imagePlugin}));

    if (!KIO::PreviewJob::availablePlugins().contains(folderPlugin)) {
        QSKIP("The folder thumbnailer of kio-extras is not installed.");
    }
    TestDir testDir;
    testDir.createDir(QStringLiteral("empty"));
    testDir.createFile(QStringLiteral("data/blob.unknownextension"), QByteArray("\x01\x02\x03"));

    updater.setIconSize(QSize(16, 16));
    updater.setPreviewsShown(true);
    QSignalSpy loadingCompletedSpy(&model, &KFileItemModel::directoryLoadingCompleted);
    model.loadDirectory(testDir.url());
    QVERIFY(loadingCompletedSpy.wait());
    QCOMPARE(model.count(), 2);
    updater.setVisibleIndexRange(0, model.count());

    const auto pixmapOf = [&](const QString &name) {
        return model.data(model.index(QUrl::fromLocalFile(testDir.path() + QLatin1Char('/') + name))).value("iconPixmap").value<QPixmap>();
    };
    QTRY_VERIFY_WITH_TIMEOUT(!pixmapOf(QStringLiteral("data")).isNull(), 10000);
    QTRY_COMPARE(updater.m_finishedItems.count(), model.count());
    QTest::qWait(200); // UNAVOIDABLE: the check of the empty folder runs in a worker thread
    QVERIFY(pixmapOf(QStringLiteral("empty")).isNull());
    QCOMPARE(pixmapOf(QStringLiteral("data")).deviceIndependentSize().toSize(), QSize(16, 16));
}

// Whale: issue #33 follow-up. Folders are asked for their preview again whenever they change (e.g.
// a version control state). A filled folder must not fall back to the outline meanwhile, which made
// folders flicker for as long as they kept changing.
void KFileItemModelRolesUpdaterTest::testAFilledFolderDoesNotFlickerWhenItChanges()
{
    if (!KIO::PreviewJob::availablePlugins().contains(QLatin1String("directorythumbnail"))) {
        QSKIP("The folder thumbnailer of kio-extras is not installed.");
    }
    TestDir testDir;
    testDir.createFile(QStringLiteral("data/blob.unknownextension"), QByteArray("\x01\x02\x03"));

    KFileItemModel model;
    KFileItemModelRolesUpdater updater(&model);
    updater.setEnabledPlugins({QStringLiteral("directorythumbnail")});
    updater.setIconSize(QSize(16, 16));
    updater.setPreviewsShown(true);
    QSignalSpy loadingCompletedSpy(&model, &KFileItemModel::directoryLoadingCompleted);
    model.loadDirectory(testDir.url());
    QVERIFY(loadingCompletedSpy.wait());
    updater.setVisibleIndexRange(0, model.count());

    const int index = model.index(QUrl::fromLocalFile(testDir.path() + QStringLiteral("/data")));
    const auto pixmap = [&]() {
        return model.data(index).value("iconPixmap").value<QPixmap>();
    };
    QTRY_VERIFY_WITH_TIMEOUT(!pixmap().isNull(), 10000);
    const qint64 filledKey = pixmap().cacheKey();

    int outlines = 0;
    int pixmapChanges = 0;
    connect(&model, &KFileItemModel::itemsChanged, this, [&](const KItemRangeList &, const QSet<QByteArray> &roles) {
        if (roles.contains("iconPixmap")) {
            ++pixmapChanges;
            outlines += pixmap().isNull() ? 1 : 0;
        }
    });
    for (int version = 1; version <= 3; ++version) {
        SmallHash data;
        data.insert("version", version);
        model.setData(index, data);
        QTRY_COMPARE_WITH_TIMEOUT(updater.m_finishedItems.count(), model.count(), 10000);
        QTRY_VERIFY(updater.m_folderIconChecks.isEmpty());
    }
    QCOMPARE(outlines, 0);
    // The very same picture: not even repainted.
    QCOMPARE(pixmapChanges, 0);
    QCOMPARE(pixmap().cacheKey(), filledKey);
}

// When a folder is entered again, the previews of its files come from memory, before the view
// is painted, instead of one by one from KIO.
void KFileItemModelRolesUpdaterTest::testPreviewsInMemoryAreAppliedAtOnce()
{
    TestDir testDir;
    const QDateTime lastYear = QDateTime::currentDateTime().addYears(-1);
    testDir.createFile(QStringLiteral("known.txt"), "known\n", lastYear);
    testDir.createFile(QStringLiteral("unknown.txt"), "unknown\n", lastYear);

    // No preview plugin: KIO delivers nothing, only the memory can.
    const QStringList plugins;
    QImage image(128, 128, QImage::Format_RGB32);
    image.fill(Qt::red);

    KFileItemModel model;
    model.setRoles({"text", "size"});
    KFileItemModelRolesUpdater updater(&model);
    updater.setEnabledPlugins(plugins);
    updater.setDevicePixelRatio(1.0);
    updater.setIconSize(QSize(64, 64));
    QSignalSpy loadingCompletedSpy(&model, &KFileItemModel::directoryLoadingCompleted);
    model.loadDirectory(testDir.url());
    QVERIFY(loadingCompletedSpy.wait());
    QCOMPARE(model.count(), 2);
    updater.setVisibleIndexRange(0, model.count());

    const int known = model.index(QUrl::fromLocalFile(testDir.path() + QStringLiteral("/known.txt")));
    const int unknown = model.index(QUrl::fromLocalFile(testDir.path() + QStringLiteral("/unknown.txt")));
    PreviewMemoryCache::instance().insert(model.fileItem(known), QSize(128, 128), 1.0, plugins, {image, true});

    updater.setPreviewsShown(true);
    // Without returning to the event loop.
    const QPixmap pixmap = model.data(known).value("iconPixmap").value<QPixmap>();
    QVERIFY(!pixmap.isNull());
    QCOMPARE(pixmap.toImage().pixelColor(pixmap.rect().center()), QColor(Qt::red));
    QVERIFY(model.data(known).value("supportsSequencing").toBool());
    QVERIFY(model.data(unknown).value("iconPixmap").value<QPixmap>().isNull());
}

void KFileItemModelRolesUpdaterTest::testPreviewMemoryCacheValidity()
{
    TestDir testDir;
    const QDateTime lastYear = QDateTime::currentDateTime().addYears(-1);
    testDir.createFile(QStringLiteral("file.txt"), "one\n", lastYear);
    testDir.createFile(QStringLiteral("new.txt"), "new\n");
    testDir.createDir(QStringLiteral("folder"), lastYear);
    const auto itemFor = [&testDir](const QString &name) {
        return KFileItem(QUrl::fromLocalFile(testDir.path() + QLatin1Char('/') + name));
    };

    const QSize size(128, 128);
    const QStringList plugins{QStringLiteral("textthumbnail")};
    QImage image(size, QImage::Format_RGB32);
    image.fill(Qt::red);
    PreviewMemoryCache &cache = PreviewMemoryCache::instance();

    const KFileItem file = itemFor(QStringLiteral("file.txt"));
    cache.insert(file, size, 1.0, plugins, {image, false});
    QVERIFY(cache.find(file, size, 1.0, plugins));
    // Other sizes and scale factors have previews of their own.
    QVERIFY(!cache.find(file, QSize(256, 256), 1.0, plugins));
    QVERIFY(!cache.find(file, size, 2.0, plugins));

    // The preview of a folder depends on its contents.
    const KFileItem folder = itemFor(QStringLiteral("folder"));
    cache.insert(folder, size, 1.0, plugins, {image, false});
    QVERIFY(!cache.find(folder, size, 1.0, plugins));

    // A file written just now might change again with the same modification time.
    const KFileItem newFile = itemFor(QStringLiteral("new.txt"));
    cache.insert(newFile, size, 1.0, plugins, {image, false});
    QVERIFY(!cache.find(newFile, size, 1.0, plugins));

    // A changed file, with the same size.
    testDir.createFile(QStringLiteral("file.txt"), "two\n", lastYear.addDays(1));
    QVERIFY(!cache.find(itemFor(QStringLiteral("file.txt")), size, 1.0, plugins));
    QVERIFY(cache.find(file, size, 1.0, plugins));

    // With other plugins the previews might look different.
    QVERIFY(!cache.find(file, size, 1.0, {}));
    QVERIFY(!cache.find(file, size, 1.0, plugins));
}

// Each update of the window may wait for the screen, so the previews must not come one by one.
void KFileItemModelRolesUpdaterTest::testReceivedPreviewsAreShownTogether()
{
    TestDir testDir;
    testDir.createFiles({QStringLiteral("a.txt"), QStringLiteral("b.txt")});
    QImage image(128, 128, QImage::Format_RGB32);
    image.fill(Qt::red);

    KFileItemModel model;
    model.setRoles({"text"});
    KFileItemModelRolesUpdater updater(&model);
    updater.setIconSize(QSize(64, 64));
    QSignalSpy loadingCompletedSpy(&model, &KFileItemModel::directoryLoadingCompleted);
    model.loadDirectory(testDir.url());
    QVERIFY(loadingCompletedSpy.wait());
    QCOMPARE(model.count(), 2);

    QSignalSpy shownSpy(&updater, &KFileItemModelRolesUpdater::previewJobFinished);
    updater.addReceivedPreview({model.fileItem(0), image, false, false});
    updater.addReceivedPreview({model.fileItem(1), image, false, false});
    QCOMPARE(shownSpy.count(), 0);
    QVERIFY(shownSpy.wait());
    // Both before the event loop continued, so there is one update of the window.
    QCOMPARE(shownSpy.count(), 2);
    QVERIFY(!model.data(0).value("iconPixmap").value<QPixmap>().isNull());
    QVERIFY(!model.data(1).value("iconPixmap").value<QPixmap>().isNull());

    // What a stopped job delivered is dropped; the next update gets it again.
    updater.addReceivedPreview({model.fileItem(0), image, false, false});
    updater.killPreviewJob();
    QVERIFY(!shownSpy.wait(200));
}

QTEST_MAIN(KFileItemModelRolesUpdaterTest)

#include "kfileitemmodelrolesupdatertest.moc"
