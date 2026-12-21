/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

// A plugin module for the tests (#35, P3): a window plugin with a panel, two actions, a menu and
// AI tools (P4), and a version control plugin for folders with ".testwindowvcs" (E1). The extension records
// what its context reports in properties, so the tests need not link the module.

#include "orcinus/aitool.h"
#include "orcinus/panel.h"
#include "orcinus/panelinfo.h"
#include "orcinus/settingspage.h"
#include "orcinus/windowcontext.h"
#include "orcinus/windowextension.h"
#include "orcinus/windowplugin.h"
#include <KVersionControlPlugin>

#include <KPluginFactory>

#include <QAction>
#include <QCheckBox>
#include <QCoreApplication>
#include <QJsonArray>
#include <QLabel>
#include <QPointer>
#include <QTimer>
#include <QVBoxLayout>
#include <QVariant>

namespace
{
class TestPanel : public Orcinus::Panel
{
    Q_OBJECT

public:
    explicit TestPanel(Orcinus::WindowContext *context)
        : m_label(new QLabel)
    {
        setObjectName(QStringLiteral("orcinusTestPanel"));
        m_label->setObjectName(QStringLiteral("orcinusTestPanelLabel"));
        m_label->setText(context->url().toString());
        connect(context, &Orcinus::WindowContext::urlChanged, m_label, [this](const QUrl &url) {
            m_label->setText(url.toString());
        });
        setProperty("activations", 0);
        setProperty("deactivations", 0);
    }

    ~TestPanel() override
    {
        delete m_label;
    }

    QWidget *widget() override
    {
        return m_label;
    }

    void activate() override
    {
        setProperty("activations", property("activations").toInt() + 1);
    }

    void deactivate() override
    {
        setProperty("deactivations", property("deactivations").toInt() + 1);
    }

private:
    QLabel *m_label;
};

/// One check box, checked by default; saved as a property of the application for the tests.
class TestSettingsPage : public Orcinus::SettingsPage
{
    Q_OBJECT

public:
    TestSettingsPage(const char *name, QWidget *parent)
        : Orcinus::SettingsPage(parent)
        , m_name(name)
        , m_box(new QCheckBox(QStringLiteral("Test Setting"), this))
    {
        setObjectName(QLatin1String(name));
        m_box->setObjectName(QLatin1String(name) + QStringLiteral("_box"));
        const QVariant value = qApp->property(name);
        m_box->setChecked(!value.isValid() || value.toBool());
        auto *layout = new QVBoxLayout(this);
        layout->addWidget(m_box);
        connect(m_box, &QCheckBox::toggled, this, &TestSettingsPage::changed);
    }

    void apply() override
    {
        qApp->setProperty(m_name, m_box->isChecked());
    }

    void restoreDefaults() override
    {
        m_box->setChecked(true);
    }

private:
    const char *const m_name;
    QCheckBox *m_box;
};

class TestExtension : public Orcinus::WindowExtension
{
    Q_OBJECT

public:
    explicit TestExtension(Orcinus::WindowContext *context)
        : Orcinus::WindowExtension(context)
    {
        setObjectName(QStringLiteral("orcinusTestExtension"));

        auto *hello = new QAction(QStringLiteral("Say Hello"), this);
        hello->setObjectName(QStringLiteral("hello"));
        hello->setShortcut(QKeySequence(Qt::CTRL | Qt::ALT | Qt::SHIFT | Qt::Key_H));
        auto *separator = new QAction(this);
        separator->setSeparator(true);
        auto *refresh = new QAction(QStringLiteral("Refresh States"), this);
        refresh->setObjectName(QStringLiteral("refresh"));
        connect(refresh, &QAction::triggered, context, &Orcinus::WindowContext::refreshItemStates);
        m_actions = {hello, separator, refresh};

        connect(context, &Orcinus::WindowContext::urlChanged, this, [this](const QUrl &url) {
            setProperty("lastUrl", url);
        });
        connect(context, &Orcinus::WindowContext::selectionChanged, this, [this](const QList<QUrl> &urls) {
            setProperty("lastSelection", QVariant::fromValue(urls));
        });
    }

    QList<Orcinus::PanelInfo> panels() const override
    {
        Orcinus::PanelInfo info(QStringLiteral("testpanel"), QStringLiteral("Test Panel"), QIcon::fromTheme(QStringLiteral("face-smile")));
        info.setDefaultArea(Qt::LeftDockWidgetArea);
        info.setDefaultShortcut(QKeySequence(Qt::CTRL | Qt::ALT | Qt::SHIFT | Qt::Key_P));
        return {info};
    }

    Orcinus::Panel *createPanel(const QString &id) override
    {
        return id == QLatin1String("testpanel") ? new TestPanel(context()) : nullptr;
    }

    Orcinus::SettingsPage *createPanelSettingsPage(const QString &id, QWidget *parent) override
    {
        return id == QLatin1String("testpanel") ? new TestSettingsPage("orcinusTestPanelSettings", parent) : nullptr;
    }

    QList<QAction *> actions() const override
    {
        return m_actions;
    }

    QString menuTitle() const override
    {
        return QStringLiteral("Test Plugin");
    }

    // AI tools: "echo" reads (answers at once), "remember" changes (answers later), "upload"
    // reaches out and is only there after setUploadTool(true); "Bad-Id" is left out by Orcinus.
    QList<Orcinus::AiToolInfo> aiTools() const override
    {
        using Kind = Orcinus::AiToolInfo::Kind;
        Orcinus::AiToolInfo echo(QStringLiteral("echo"), QStringLiteral("Echo"), QStringLiteral("Returns the text and the folder."), Kind::Read);
        echo.setProperties({{QStringLiteral("text"), QJsonObject{{QStringLiteral("type"), QStringLiteral("string")}}},
                            {QStringLiteral("times"), QJsonObject{{QStringLiteral("type"), QStringLiteral("integer")}}}});
        echo.setRequired({QStringLiteral("text")});
        Orcinus::AiToolInfo remember(QStringLiteral("remember"),
                                     QStringLiteral("Remember"),
                                     QStringLiteral("Keeps the text in the plugin."),
                                     Kind::LocalChange);
        remember.setProperties({{QStringLiteral("text"), QJsonObject{{QStringLiteral("type"), QStringLiteral("string")}}}});
        QList<Orcinus::AiToolInfo> tools{echo, remember, Orcinus::AiToolInfo(QStringLiteral("Bad-Id"), QStringLiteral("Bad"), {}, Kind::Read)};
        if (m_uploadTool) {
            Orcinus::AiToolInfo upload(QStringLiteral("upload"), QStringLiteral("Upload"), QStringLiteral("Sends nothing anywhere."), Kind::Remote);
            upload.setDefaultPermission(Orcinus::AiToolInfo::Permission::Denied);
            tools.append(upload);
        }
        return tools;
    }

    void callAiTool(Orcinus::AiToolCall *call) override
    {
        setProperty("aiCalls", property("aiCalls").toInt() + 1);
        const QJsonObject arguments = call->arguments();
        if (call->toolId() == QLatin1String("echo")) {
            call->finish({{QStringLiteral("text"), arguments.value(QLatin1String("text"))}, {QStringLiteral("folder"), context()->url().toString()}});
            return;
        }
        if (call->toolId() == QLatin1String("remember")) {
            // Later, as a real plugin would after a process.
            QTimer::singleShot(0, this, [this, call = QPointer<Orcinus::AiToolCall>(call), text = arguments.value(QLatin1String("text")).toString()] {
                if (call && !call->isDone()) {
                    setProperty("remembered", text);
                    call->finish({{QStringLiteral("kept"), true}}, QStringLiteral("Remembered: %1").arg(text));
                }
            });
            return;
        }
        WindowExtension::callAiTool(call);
    }

    Q_INVOKABLE void setUploadTool(bool on)
    {
        m_uploadTool = on;
        Q_EMIT aiToolsChanged();
    }

private:
    QList<QAction *> m_actions;
    bool m_uploadTool = false;
};

class TestModuleVcsPlugin : public KVersionControlPlugin
{
    Q_OBJECT

public:
    explicit TestModuleVcsPlugin(QObject *parent)
        : KVersionControlPlugin(parent)
    {
    }

    QString fileName() const override
    {
        return QStringLiteral(".testwindowvcs");
    }
    bool beginRetrieval(const QString &) override
    {
        return true;
    }
    void endRetrieval() override
    {
    }
    ItemVersion itemVersion(const KFileItem &) const override
    {
        return NormalVersion;
    }
    QList<QAction *> versionControlActions(const KFileItemList &) const override
    {
        return {};
    }
    QList<QAction *> outOfVersionControlActions(const KFileItemList &) const override
    {
        return {};
    }
};

class TestWindowPlugin : public Orcinus::WindowPlugin
{
    Q_OBJECT

public:
    explicit TestWindowPlugin(QObject *parent)
        : Orcinus::WindowPlugin(parent)
    {
    }

    Orcinus::WindowExtension *createExtension(Orcinus::WindowContext *context) override
    {
        return new TestExtension(context);
    }

    bool hasSettings() const override
    {
        return true;
    }

    QList<Orcinus::SettingsPage *> createSettingsPages(QWidget *parent) override
    {
        auto *general = new TestSettingsPage("orcinusTestPluginSettings", parent);
        general->setTitle(QStringLiteral("General"));
        // Without a title: Orcinus names it.
        auto *more = new TestSettingsPage("orcinusTestPluginSettings2", parent);
        return {general, more};
    }
};
}

#if defined(TEST_WINDOW_OFF)
K_PLUGIN_FACTORY_WITH_JSON(TestWindowPluginFactory, "orcinus_testwindow_off.json", registerPlugin<TestWindowPlugin>(); registerPlugin<TestModuleVcsPlugin>();)
#elif defined(TEST_WINDOW_WRONGAPI)
K_PLUGIN_FACTORY_WITH_JSON(TestWindowPluginFactory, "orcinus_testwindow_wrongapi.json", registerPlugin<TestWindowPlugin>();
                           registerPlugin<TestModuleVcsPlugin>();)
#else
K_PLUGIN_FACTORY_WITH_JSON(TestWindowPluginFactory, "orcinus_testwindow.json", registerPlugin<TestWindowPlugin>(); registerPlugin<TestModuleVcsPlugin>();)
#endif

#include "testwindowplugin.moc"
