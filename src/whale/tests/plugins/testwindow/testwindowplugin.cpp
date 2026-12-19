/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

// A plugin module for the tests (#35, P3): a window plugin with a panel, two actions and a menu,
// and a version control plugin for folders with ".testwindowvcs" (E1). The extension records
// what its context reports in properties, so the tests need not link the module.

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
#include <QLabel>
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

private:
    QList<QAction *> m_actions;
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

    Orcinus::SettingsPage *createSettingsPage(QWidget *parent) override
    {
        return new TestSettingsPage("orcinusTestPluginSettings", parent);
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
