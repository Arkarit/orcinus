/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include <Orcinus/View>
#include <Orcinus/ViewContext>
#include <Orcinus/ViewPlugin>

#include <KPluginFactory>

#include <QLabel>
#include <QPointer>

namespace
{
/// Shows the location of its view area.
class HelloView : public Orcinus::View
{
public:
    HelloView(Orcinus::ViewContext *context, QObject *parent)
        : Orcinus::View(context, parent)
        , m_label(new QLabel)
    {
        m_label->setAlignment(Qt::AlignCenter);
        m_label->setFocusPolicy(Qt::StrongFocus);
        updateText();
        connect(context, &Orcinus::ViewContext::urlChanged, this, &HelloView::updateText);
    }

    ~HelloView() override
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
        m_label->setText(context()->url().toDisplayString(QUrl::PreferLocalFile));
    }

    QPointer<QLabel> m_label;
};
}

class HelloViewPlugin : public Orcinus::ViewPlugin
{
    Q_OBJECT

public:
    explicit HelloViewPlugin(QObject *parent)
        : Orcinus::ViewPlugin(parent)
    {
    }

    Orcinus::View *createView(Orcinus::ViewContext *context, QObject *parent) override
    {
        return new HelloView(context, parent);
    }
};

K_PLUGIN_CLASS_WITH_JSON(HelloViewPlugin, "orcinus_helloview.json")

#include "helloviewplugin.moc"
