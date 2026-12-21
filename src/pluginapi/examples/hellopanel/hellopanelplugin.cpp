/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include <Orcinus/Panel>
#include <Orcinus/PanelInfo>
#include <Orcinus/SettingsPage>
#include <Orcinus/WindowContext>
#include <Orcinus/WindowExtension>
#include <Orcinus/WindowPlugin>

#include <KPluginFactory>

#include <QAction>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>

namespace
{
/// The greeting. A real plugin would save it, e.g. with KConfig.
QString s_greeting = QStringLiteral("Hello");

/// Shown on the page "Plugins" of Orcinus' settings.
class HelloSettingsPage : public Orcinus::SettingsPage
{
public:
    explicit HelloSettingsPage(QWidget *parent)
        : Orcinus::SettingsPage(parent)
        , m_greeting(new QLineEdit(s_greeting, this))
    {
        auto *layout = new QFormLayout(this);
        layout->addRow(QStringLiteral("Greeting:"), m_greeting);
        connect(m_greeting, &QLineEdit::textChanged, this, &HelloSettingsPage::changed);
    }

    void apply() override
    {
        s_greeting = m_greeting->text();
    }

    void restoreDefaults() override
    {
        m_greeting->setText(QStringLiteral("Hello"));
    }

private:
    QLineEdit *m_greeting;
};

/// Shows the folder and the number of selected items of the active view.
class HelloPanel : public Orcinus::Panel
{
public:
    explicit HelloPanel(Orcinus::WindowContext *context)
        : m_context(context)
        , m_label(new QLabel)
    {
        m_label->setAlignment(Qt::AlignCenter);
        m_label->setWordWrap(true);
        connect(context, &Orcinus::WindowContext::urlChanged, this, &HelloPanel::updateText);
        connect(context, &Orcinus::WindowContext::selectionChanged, this, &HelloPanel::updateText);
        updateText();
    }

    ~HelloPanel() override
    {
        delete m_label;
    }

    QWidget *widget() override
    {
        return m_label;
    }

private:
    void updateText()
    {
        m_label->setText(QStringLiteral("%1\n%2 selected").arg(m_context->url().toDisplayString()).arg(m_context->selectedItems().size()));
    }

    Orcinus::WindowContext *m_context;
    QLabel *m_label;
};

/// A panel, an action and a menu "Hello" in each main window.
class HelloExtension : public Orcinus::WindowExtension
{
public:
    explicit HelloExtension(Orcinus::WindowContext *context)
        : Orcinus::WindowExtension(context)
        , m_greet(new QAction(QIcon::fromTheme(QStringLiteral("face-smile")), QStringLiteral("Greet the Folder"), this))
    {
        m_greet->setObjectName(QStringLiteral("greet")); // the ID for shortcuts and toolbars
        connect(m_greet, &QAction::triggered, this, [this]() {
            QMessageBox::information(this->context()->window(),
                                     QStringLiteral("Hello"),
                                     QStringLiteral("%1, %2!").arg(s_greeting, this->context()->url().fileName()));
        });
    }

    QList<Orcinus::PanelInfo> panels() const override
    {
        return {Orcinus::PanelInfo(QStringLiteral("hello"), QStringLiteral("Hello"), QIcon::fromTheme(QStringLiteral("face-smile")))};
    }

    Orcinus::Panel *createPanel(const QString &id) override
    {
        return id == QLatin1String("hello") ? new HelloPanel(context()) : nullptr;
    }

    QList<QAction *> actions() const override
    {
        return {m_greet};
    }

    QString menuTitle() const override
    {
        return QStringLiteral("&Hello");
    }

private:
    QAction *m_greet;
};

class HelloPanelPlugin : public Orcinus::WindowPlugin
{
public:
    explicit HelloPanelPlugin(QObject *parent)
        : Orcinus::WindowPlugin(parent)
    {
    }

    Orcinus::WindowExtension *createExtension(Orcinus::WindowContext *context) override
    {
        return new HelloExtension(context);
    }

    bool hasSettings() const override
    {
        return true;
    }

    QList<Orcinus::SettingsPage *> createSettingsPages(QWidget *parent) override
    {
        // One page: no tabs, unless the plugin also has AI tools.
        auto *page = new HelloSettingsPage(parent);
        page->setTitle(QStringLiteral("General"));
        return {page};
    }
};
}

K_PLUGIN_CLASS_WITH_JSON(HelloPanelPlugin, "orcinus_hellopanel.json")

#include "hellopanelplugin.moc"
