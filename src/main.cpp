/*
 * SPDX-FileCopyrightText: 2006 Peter Penz <peter.penz19@gmail.com>
 * SPDX-FileCopyrightText: 2006 Stefan Monov <logixoul@gmail.com>
 * SPDX-FileCopyrightText: 2015 Mathieu Tarral <mathieu.tarral@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "admin/workerintegration.h"
#include "config-dolphin.h"
#include "dbusinterface.h"
#include "dolphin_generalsettings.h"
#include "dolphindebug.h"
#include "dolphinmainwindow.h"
#include "dolphinviewcontainer.h"
#include "global.h"
#include "kitemviews/previewjobkill.h"
#include "settings/viewmodes/viewmodesettings.h"
#if WHALE_ENABLE_AI
#include "whaleaiagents.h" // Whale
#include "whaleaipanel.h" // Whale
#endif
#include "whaledefaultstyles.h" // Whale
#include "whaledensitystyle.h" // Whale
#include "whalesplitviewstartup.h" // Whale
#include "whalestylemanager.h" // Whale
#include "whalestyles.h" // Whale
#if HAVE_KUSERFEEDBACK
#include "userfeedback/dolphinfeedbackprovider.h"
#endif
#if WHALE_ENABLE_DEV_MCP
#include "whaledevautomation.h" // Whale: development automation
#endif

#include <KAboutData>
#include <KConfigGui>
#include <KCrash>
#include <KDBusService>
#include <KIO/PreviewJob>
#include <KIconTheme>
#include <KLocalizedString>
#include <KSharedConfig>
#include <KWindowSystem>

#define HAVE_STYLE_MANAGER __has_include(<KStyleManager>)
#if HAVE_STYLE_MANAGER
#include <KStyleManager>
#endif

#include <QApplication>
#include <QCommandLineParser>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QEvent>
#include <QSessionManager>

#if HAVE_X11
#include <private/qtx11extras_p.h>
#endif

#ifndef Q_OS_WIN
#include <unistd.h>
#endif
#include <cstdlib>
#include <iostream>

#ifdef Q_OS_MACOS
#include <QFileInfo>
#include <QFileOpenEvent>
#include <QPointer>

// macOS sends "open folder" and "reveal file" requests as Apple Events, which Qt delivers as QFileOpenEvent.
class FileOpenEventFilter : public QObject
{
public:
    explicit FileOpenEventFilter(DolphinMainWindow *window)
        : m_window(window)
    {
    }

    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (event->type() != QEvent::FileOpen || !m_window) {
            return QObject::eventFilter(watched, event);
        }
        const QUrl url = static_cast<QFileOpenEvent *>(event)->url();
        if (QFileInfo(url.toLocalFile()).isDir()) {
            m_window->openDirectories({url}, false);
        } else {
            m_window->openFiles({url}, false);
        }
        m_window->show();
        m_window->raise();
        m_window->QWidget::activateWindow(); // DolphinMainWindow::activateWindow(token) hides this overload
        return true;
    }

private:
    QPointer<DolphinMainWindow> m_window;
};
#endif

int main(int argc, char **argv)
{
#ifndef Q_OS_WIN
    // Prohibit using sudo or kdesu (but allow using the root user directly)
    if (getuid() == 0 && (!qEnvironmentVariableIsEmpty("SUDO_USER") || !qEnvironmentVariableIsEmpty("KDESU_USER"))) {
        QCoreApplication app(argc, argv); // Needed for the xi18ndc() call below.
        std::cout << qPrintable(
            xi18ndc(TRANSLATION_DOMAIN,
                    "@info:shell %1 is a terminal command",
                    "Running <application>Orcinus</application> with <command>sudo</command> is discouraged. Please run <icode>%1</icode> instead.",
                    QStringLiteral(WHALE_EXECUTABLE " --sudo")))
                  << '\n';
        // We could perform a privilege de-escalation here and continue as normal. It is a bit safer though to simply let the user restart without sudo.
        return EXIT_FAILURE;
    }
#endif

    /**
     * trigger initialisation of proper icon theme
     */
    KIconTheme::initTheme();

    QApplication app(argc, argv);
    PreviewJobKill::installFinishedJobTimeoutGuard(); // KIO < 6.25 preview timeout crash
    app.setWindowIcon(QIcon::fromTheme(QStringLiteral(WHALE_APP_ID), app.windowIcon()));

#if HAVE_STYLE_MANAGER
    /**
     * trigger initialisation of proper application style
     */
    KStyleManager::initStyle();
#else
    /**
     * For Windows and macOS: use Breeze if available
     * Of all tested styles that works the best for us
     */
#if defined(Q_OS_MACOS) || defined(Q_OS_WIN)
    QApplication::setStyle(QStringLiteral("breeze"));
#endif
#endif

    KLocalizedString::setApplicationDomain(TRANSLATION_DOMAIN);

    QString displayName = i18n(WHALE_DISPLAY_NAME);
    if (WHALE_DEV_BUILD) {
        // Tells a development build apart from the regular Whale in window titles. Only the
        // display name changes: D-Bus paths, configuration and sessions stay the same.
        displayName += QStringLiteral("-Dev");
    }

    KAboutData aboutData(
        QStringLiteral(WHALE_COMPONENT),
        displayName,
        QStringLiteral(WHALE_VERSION),
        i18nc("@title", "File Manager"),
        KAboutLicense::GPL,
        i18nc("@info:credit", "© 2006–%1 The Dolphin Developers", QStringLiteral("2026"))); // years term not localized, pass as string, not int
    aboutData.setOrganizationDomain(QByteArrayLiteral(WHALE_ORG_DOMAIN));
    aboutData.setDesktopFileName(QStringLiteral(WHALE_APP_ID));
    aboutData.setHomepage(QStringLiteral(WHALE_HOMEPAGE));
    aboutData.setBugAddress(QByteArrayLiteral(WHALE_BUG_URL));
    // The Authors tab is one list: Orcinus' authors first, then Dolphin's, each task prefixed
    // with its project. The prefix is a separate string so Dolphin's translations still apply.
    const auto projectTask = [](const QString &project, const QString &task) {
        return i18nc("@info:credit %1 is a project name (Orcinus or Dolphin), %2 a task in it", "%1: %2", project, task);
    };
    const auto orcinusTask = [&projectTask](const QString &task) {
        return projectTask(QStringLiteral("Orcinus"), task);
    };
    const auto dolphinTask = [&projectTask](const QString &task) {
        return projectTask(QStringLiteral("Dolphin"), task);
    };
    aboutData.addAuthor(i18nc("@info:credit", "Arkarit (Heiko Achilles)"),
                        orcinusTask(i18nc("@info:credit", "Maintainer and developer")),
                        QStringLiteral("orcinus-filemanager@online.de"));
    aboutData.addAuthor(i18nc("@info:credit", "Claude Code"), orcinusTask(i18nc("@info:credit", "Developer (AI agent)")));
    aboutData.addAuthor(i18nc("@info:credit", "Codex"), orcinusTask(i18nc("@info:credit", "Graphics (AI agent)")));
    aboutData.addAuthor(i18nc("@info:credit", "Felix Ernst"),
                        dolphinTask(i18nc("@info:credit", "Maintainer (since 2021) and developer")),
                        QStringLiteral("felixernst@kde.org"));
    aboutData.addAuthor(i18nc("@info:credit", "Méven Car"),
                        dolphinTask(i18nc("@info:credit", "Maintainer (since 2021) and developer (since 2019)")),
                        QStringLiteral("meven@kde.org"));
    aboutData.addAuthor(i18nc("@info:credit", "Elvis Angelaccio"),
                        dolphinTask(i18nc("@info:credit", "Maintainer (2018–2021) and developer")),
                        QStringLiteral("elvis.angelaccio@kde.org"));
    aboutData.addAuthor(i18nc("@info:credit", "Emmanuel Pescosta"),
                        dolphinTask(i18nc("@info:credit", "Maintainer (2014–2018) and developer")),
                        QStringLiteral("emmanuelpescosta099@gmail.com"));
    aboutData.addAuthor(i18nc("@info:credit", "Frank Reininghaus"),
                        dolphinTask(i18nc("@info:credit", "Maintainer (2012–2014) and developer")),
                        QStringLiteral("frank78ac@googlemail.com"));
    aboutData.addAuthor(i18nc("@info:credit", "Peter Penz"),
                        dolphinTask(i18nc("@info:credit", "Maintainer and developer (2006–2012)")),
                        QStringLiteral("peter.penz19@gmail.com"));
    aboutData.addAuthor(i18nc("@info:credit", "Sebastian Trüg"), dolphinTask(i18nc("@info:credit", "Developer")), QStringLiteral("trueg@kde.org"));
    aboutData.addAuthor(i18nc("@info:credit", "David Faure"), dolphinTask(i18nc("@info:credit", "Developer")), QStringLiteral("faure@kde.org"));
    aboutData.addAuthor(i18nc("@info:credit", "Aaron J. Seigo"), dolphinTask(i18nc("@info:credit", "Developer")), QStringLiteral("aseigo@kde.org"));
    aboutData.addAuthor(i18nc("@info:credit", "Rafael Fernández López"), dolphinTask(i18nc("@info:credit", "Developer")), QStringLiteral("ereslibre@kde.org"));
    aboutData.addAuthor(i18nc("@info:credit", "Kevin Ottens"), dolphinTask(i18nc("@info:credit", "Developer")), QStringLiteral("ervin@kde.org"));
    aboutData.addAuthor(i18nc("@info:credit", "Holger Freyther"), dolphinTask(i18nc("@info:credit", "Developer")), QStringLiteral("freyther@gmx.net"));
    aboutData.addAuthor(i18nc("@info:credit", "Max Blazejak"), dolphinTask(i18nc("@info:credit", "Developer")), QStringLiteral("m43ksrocks@gmail.com"));
    aboutData.addAuthor(i18nc("@info:credit", "Michael Austin"),
                        dolphinTask(i18nc("@info:credit", "Documentation")),
                        QStringLiteral("tuxedup@users.sourceforge.net"));
    aboutData.addAuthor(i18nc("@info:credit", "Yuma Kakei"), dolphinTask(i18nc("@info:credit", "Documentation")), QStringLiteral("yumasansansan@gmail.com"));

    KAboutData::setApplicationData(aboutData);
    KCrash::initialize();

    QCommandLineParser parser;
    aboutData.setupCommandLine(&parser);

    // command line options
    parser.addOption(QCommandLineOption(QStringList() << QStringLiteral("select"),
                                        i18nc("@info:shell",
                                              "The files and folders passed as arguments "
                                              "will be selected.")));
    parser.addOption(QCommandLineOption(QStringList() << QStringLiteral("split"), i18nc("@info:shell", "Orcinus will get started with a split view.")));
    parser.addOption(QCommandLineOption(QStringList() << QStringLiteral("new-window"), i18nc("@info:shell", "Orcinus will explicitly open in a new window.")));
    {
        // Whale (VS): internal, from "Pop out" (Dolphin::ViewStyleOption).
        QCommandLineOption viewStyleOption(QString::fromLatin1(Dolphin::ViewStyleOption));
        viewStyleOption.setValueName(QStringLiteral("style"));
        viewStyleOption.setFlags(QCommandLineOption::HiddenFromHelp);
        parser.addOption(viewStyleOption);
    }
    parser.addOption(QCommandLineOption(QStringList() << QStringLiteral("sudo") << QStringLiteral("admin"),
                                        i18nc("@info:shell", "Set up Orcinus for administrative tasks.")));
#if WHALE_PROVIDE_FILEMANAGER1
    parser.addOption(
        QCommandLineOption(QStringList() << QStringLiteral("daemon"), i18nc("@info:shell", "Start Orcinus Daemon (only required for DBus Interface).")));
#endif
#ifdef BUILD_TESTING
    {
        QCommandLineOption selfTestOption(QStringLiteral("self-test"));
        parser.addOption(selfTestOption);
    }
#endif
    parser.addPositionalArgument(QStringLiteral("+[Url]"), i18nc("@info:shell", "Document to open"));

    parser.process(app);
    aboutData.processCommandLine(&parser);

    WhaleSplitViewStartup::migrate();
    // Whale (VS): a view popped out of a split view comes with its style and on its own.
    const QByteArray viewStyle = QByteArray::fromBase64(parser.value(QString::fromLatin1(Dolphin::ViewStyleOption)).toLatin1(),
                                                        QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals);
    const bool splitView = viewStyle.isEmpty() && (parser.isSet(QStringLiteral("split")) || WhaleSplitViewStartup::openInSplitView());
    const bool openFiles = parser.isSet(QStringLiteral("select"));
    const bool adminWorkerInfoWanted = parser.isSet(QStringLiteral("sudo")) || parser.isSet(QStringLiteral("admin"));
    const QStringList args = parser.positionalArguments();
    QList<QUrl> urls = Dolphin::validateUris(args);
    // We later mutate urls, so we need to store if it was empty originally
    const bool startedWithURLs = !urls.isEmpty();

    if (adminWorkerInfoWanted || std::any_of(urls.cbegin(), urls.cend(), [](const QUrl &url) {
            return url.scheme() == QStringLiteral("admin");
        })) {
        Admin::guideUserTowardsInstallingAdminWorker();
    }

#if WHALE_PROVIDE_FILEMANAGER1
    if (parser.isSet(QStringLiteral("daemon"))) {
        // Prevent KApplicationLauncherJob from cause the application to quit on job finish.
        QCoreApplication::setQuitLockEnabled(false);

        // Disable session management for the daemonized version
        // See https://bugs.kde.org/show_bug.cgi?id=417219
        auto disableSessionManagement = [](QSessionManager &sm) {
            sm.setRestartHint(QSessionManager::RestartNever);
        };
        QObject::connect(&app, &QGuiApplication::commitDataRequest, disableSessionManagement);
        QObject::connect(&app, &QGuiApplication::saveStateRequest, disableSessionManagement);

#ifdef FLATPAK
        KDBusService dolphinDBusService(KDBusService::NoExitOnFailure);
#else
        KDBusService dolphinDBusService;
#endif
        DBusInterface interface;
        interface.setAsDaemon();
        return app.exec();
    }
#endif

    if (!parser.isSet(QStringLiteral("new-window"))) {
        QString token;
        if (KWindowSystem::isPlatformWayland()) {
            token = qEnvironmentVariable("XDG_ACTIVATION_TOKEN");
        } else if (KWindowSystem::isPlatformX11()) {
#if HAVE_X11
            token = QX11Info::nextStartupId();
#endif
        }

        if (Dolphin::attachToExistingInstance(urls, openFiles, splitView, QString(), token)) {
            // Successfully attached to existing instance of Dolphin
            return 0;
        }
    }

    if (!startedWithURLs) {
        // We need at least one URL to open Dolphin
        urls.append(Dolphin::homeUrl());
    }

    if (splitView && urls.size() < 2) {
        // Split view does only make sense if we have at least 2 URLs
        urls.append(urls.last());
    }

    // Whale: a new user gets the shipped profiles once and starts with one of them. Read before
    // the window is created; it writes the settings version.
    const bool firstStart = GeneralSettings::version() < 200;
    bool startWithStyle = false;
    if (firstStart) {
        // Whale: a new user gets the compact information density in every view mode (ID1); the
        // kcfg default stays Normal, Dolphin's look, for existing users. Until the first window
        // is closed normally every start counts as the first one, so a density already chosen
        // is kept.
        const KSharedConfig::Ptr config = KSharedConfig::openConfig();
        const std::pair<DolphinView::Mode, const char *> modes[] = {{DolphinView::IconsView, "IconsMode"},
                                                                    {DolphinView::CompactView, "CompactMode"},
                                                                    {DolphinView::DetailsView, "DetailsMode"},
                                                                    {DolphinView::ColumnsView, "ColumnsMode"}};
        for (const auto &[mode, group] : modes) {
            if (config->group(QLatin1String(group)).hasKey("Density")) {
                continue;
            }
            ViewModeSettings settings(mode);
            settings.setDensity(ViewModeSettings::Density::Compact);
            settings.save();
        }
        // Whale: and the compact toolbar density (TD1), unless one was chosen already.
        if (!WhaleToolbarSettings::self()->hasToolbarDensity()) {
            WhaleToolbarSettings::self()->setToolbarDensity(WhaleToolbarSettings::Density::Compact);
        }

        WhaleStyles *styles = WhaleStyles::self();
        if (WhaleDefaultStyles::seed(styles->editableStore())) {
            styles->save();
            startWithStyle = true;
        }
#if WHALE_ENABLE_AI
        WhaleAiAgents::initReopenConversation(); // Whale: AI18, off for existing users
#endif
    }

    // Whale: the toolbar density wraps the application style before the first widget exists (TD1).
    WhaleDensityStyle::follow();

    DolphinMainWindow *mainWindow = new DolphinMainWindow();

    if (openFiles) {
        mainWindow->openFiles(urls, splitView);
    } else {
        mainWindow->openDirectories(urls, splitView);
    }

#ifdef BUILD_TESTING
    if (parser.isSet(QStringLiteral("self-test"))) {
        const auto finishSelfTest = [mainWindow](int exitCode) {
            delete mainWindow;
            QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
            QCoreApplication::exit(exitCode);
        };
        const auto failSelfTest = [finishSelfTest] {
            qCWarning(DolphinDebug) << "Self-test: loading the initial directory failed.";
            finishSelfTest(EXIT_FAILURE);
        };
        const DolphinView *view = mainWindow->activeViewContainer()->view();
        QObject::connect(
            view,
            &DolphinView::directoryLoadingCompleted,
            mainWindow,
            [finishSelfTest] {
                finishSelfTest(EXIT_SUCCESS);
            },
            Qt::QueuedConnection);
        QObject::connect(view, &DolphinView::directoryLoadingCanceled, mainWindow, failSelfTest, Qt::QueuedConnection);
        QObject::connect(view, &DolphinView::errorMessage, mainWindow, failSelfTest, Qt::QueuedConnection);
    }
#endif

    mainWindow->show();

    // Allow starting Dolphin on a system that is not running DBus:
    KDBusService::StartupOptions serviceOptions = KDBusService::Multiple;
    if (!QDBusConnection::sessionBus().isConnected()) {
        serviceOptions |= KDBusService::NoExitOnFailure;
    }
    KDBusService dolphinDBusService(serviceOptions);
#if WHALE_PROVIDE_FILEMANAGER1
    DBusInterface interface;
#endif
#if WHALE_ENABLE_DEV_MCP
    WhaleDevAutomation::startIfRequested(mainWindow); // Whale: development automation, only with WHALE_DEV_MCP=1
#endif

    if (!app.isSessionRestored()) {
        KConfigGui::setSessionConfig(QStringLiteral(WHALE_COMPONENT), QStringLiteral(WHALE_COMPONENT));
    }

    // Only restore session if:
    // 1. Not explicitly opening a new instance
    // 2. The "remember state" setting is enabled or session restoration after
    //    reboot is in use
    // 3. This is the first instance or restoring multiple instances with
    //    session restoration after reboot enabled
    // 4. There is a session available to restore
    if (app.isSessionRestored() || (!parser.isSet(QStringLiteral("new-window")) && GeneralSettings::rememberOpenedTabs())) {
        // Get saved state data for the last-closed Dolphin instance
        const auto instancesCount = Dolphin::dolphinGuiInstanceCount();
        if (instancesCount == 1 || (app.isSessionRestored() && instancesCount > 0)) {
            const QString className = KXmlGuiWindow::classNameOfToplevel(1);
            if (className == QLatin1String("DolphinMainWindow")) {
                mainWindow->restore(1);
                // If the user passed any URLs to Dolphin, open those in the
                // window after session-restoring it
                if (startedWithURLs) {
                    if (openFiles) {
                        mainWindow->openFiles(urls, splitView);
                    } else {
                        mainWindow->openDirectories(urls, splitView);
                    }
                }
            } else {
                qCWarning(DolphinDebug) << "Unknown class " << className << " in session saved data!";
            }
        }
    } else if (splitView) {
        // if split mode is set by default and we do not restore last session view
        // we need to call it to properly activate dolphin view
        if (openFiles) {
            mainWindow->openFiles(urls, splitView);
        } else {
            mainWindow->openDirectories(urls, splitView);
        }
    }

    if (!viewStyle.isEmpty()) {
        // A window of its own, whatever new windows open with otherwise.
        mainWindow->closeRightSplitView();
        mainWindow->activeViewContainer()->view()->setOwnStyleData(viewStyle);
    }

    if (viewStyle.isEmpty()) {
        // Whale: every new window opens with the startup profile, on top of what the window
        // restored or remembered (a new user's first window with the shipped start profile).
        WhaleStyleManager::ensure(mainWindow)->applyStartupStyle(startWithStyle);
    }

    mainWindow->setSessionAutoSaveEnabled(GeneralSettings::rememberOpenedTabs());

#if WHALE_ENABLE_AI
    // Whale: AI18, the last conversation with the agent, also without the last session's tabs.
    if (!parser.isSet(QStringLiteral("new-window"))) {
        if (auto *aiPanel = mainWindow->findChild<WhaleAiPanel *>()) {
            aiPanel->reopenLastConversation();
        }
    }
#endif

#ifdef Q_OS_MACOS
    app.installEventFilter(new FileOpenEventFilter(mainWindow));
#endif

    if (adminWorkerInfoWanted) {
        Admin::guideUserTowardsUsingAdminWorker();
    }

#if HAVE_KUSERFEEDBACK
    auto feedbackProvider = DolphinFeedbackProvider::instance();
    Q_UNUSED(feedbackProvider)
#endif

    return app.exec(); // krazy:exclude=crash;
}
