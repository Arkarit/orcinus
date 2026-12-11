/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include <Orcinus/Panel>
#include <Orcinus/PanelInfo>
#include <Orcinus/WindowContext>
#include <Orcinus/WindowExtension>
#include <Orcinus/WindowPlugin>

#include <KPluginFactory>

#include <QAction>
#include <QLabel>
#include <QMessageBox>

namespace
{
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
            QMessageBox::information(this->context()->window(), QStringLiteral("Hello"), QStringLiteral("Hello, %1!").arg(this->context()->url().fileName()));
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
};
}

K_PLUGIN_CLASS_WITH_JSON(HelloPanelPlugin, "orcinus_hellopanel.json")

#include "hellopanelplugin.moc"
