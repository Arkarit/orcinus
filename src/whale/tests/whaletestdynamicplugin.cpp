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
 * A test view that offers Zoom in folders whose name ends with "-zoom", or when its
 * state says so (state "zoom"). It reports every change with capabilitiesChanged().
 */
class DynamicView : public Orcinus::View
{
public:
    DynamicView(Orcinus::ViewContext *context, QObject *parent)
        : Orcinus::View(context, parent)
        , m_label(new QLabel)
    {
        m_label->setObjectName(QStringLiteral("whaleTestDynamicView"));
        m_label->setFocusPolicy(Qt::StrongFocus);
        m_label->setText(QStringLiteral("Dynamic test view"));
        connect(context, &Orcinus::ViewContext::urlChanged, this, &DynamicView::update);
        m_zoomable = isZoomable();
    }

    ~DynamicView() override
    {
        delete m_label;
    }

    QWidget *widget() override
    {
        return m_label;
    }

    Orcinus::ViewCapabilities capabilities() const override
    {
        using C = Orcinus::ViewCapability;
        return C::Selection | C::MultiSelection | C::HostOrder | (m_zoomable ? Orcinus::ViewCapabilities(C::Zoom) : Orcinus::ViewCapabilities());
    }

    QByteArray saveState() const override
    {
        return m_zoomState ? QByteArrayLiteral("zoom") : QByteArray();
    }

    void restoreState(const QByteArray &state) override
    {
        m_zoomState = state == "zoom";
        update();
    }

private:
    bool isZoomable() const
    {
        return m_zoomState || context()->url().path().endsWith(QLatin1String("-zoom"));
    }

    void update()
    {
        if (isZoomable() != m_zoomable) {
            m_zoomable = !m_zoomable;
            Q_EMIT capabilitiesChanged();
        }
    }

    QPointer<QLabel> m_label;
    bool m_zoomState = false;
    bool m_zoomable = false;
};
}

class WhaleTestDynamicPlugin : public Orcinus::ViewPlugin
{
    Q_OBJECT

public:
    explicit WhaleTestDynamicPlugin(QObject *parent)
        : Orcinus::ViewPlugin(parent)
    {
    }

    Orcinus::View *createView(Orcinus::ViewContext *context, QObject *parent) override
    {
        return new DynamicView(context, parent);
    }
};

K_PLUGIN_CLASS_WITH_JSON(WhaleTestDynamicPlugin, "whale_test_dynamic.json")

#include "whaletestdynamicplugin.moc"
