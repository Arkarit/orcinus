/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "orcinus/view.h"
#include "orcinus/viewcontext.h"
#include "orcinus/viewplugin.h"

#include <KPluginFactory>

#include <QLabel>
#include <QPointer>

namespace
{
/**
 * Shows a greeting and the location of the view area.
 */
class WhaleHelloView : public Orcinus::View
{
public:
    WhaleHelloView(Orcinus::ViewContext *context, QObject *parent)
        : Orcinus::View(context, parent)
        , m_label(new QLabel)
    {
        m_label->setAlignment(Qt::AlignCenter);
        // Clicking the view must give it the focus, which activates its view area.
        m_label->setFocusPolicy(Qt::StrongFocus);
        updateText();
        connect(context, &Orcinus::ViewContext::urlChanged, this, &WhaleHelloView::updateText);
    }

    ~WhaleHelloView() override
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
        m_label->setText(QStringLiteral("Hello from a Whale view plugin.\n%1").arg(context()->url().toDisplayString(QUrl::PreferLocalFile)));
    }

    QPointer<QLabel> m_label;
};
}

class WhaleHelloPlugin : public Orcinus::ViewPlugin
{
    Q_OBJECT

public:
    explicit WhaleHelloPlugin(QObject *parent)
        : Orcinus::ViewPlugin(parent)
    {
    }

    Orcinus::View *createView(Orcinus::ViewContext *context, QObject *parent) override
    {
        return new WhaleHelloView(context, parent);
    }
};

K_PLUGIN_CLASS_WITH_JSON(WhaleHelloPlugin, "whale_hello.json")

#include "whalehelloplugin.moc"
