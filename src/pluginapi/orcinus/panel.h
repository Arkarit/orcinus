/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#ifndef ORCINUS_PANEL_H
#define ORCINUS_PANEL_H

#include "orcinus/orcinusplugins_export.h"

#include <QObject>

#include <memory>

class QWidget;

namespace Orcinus
{
class PanelPrivate;

/**
 * @brief A panel of a WindowExtension, shown as a dock widget of the main window.
 */
class ORCINUSPLUGINS_EXPORT Panel : public QObject
{
    Q_OBJECT

public:
    explicit Panel(QObject *parent = nullptr);
    ~Panel() override;

    /**
     * @return The widget of the panel. The same widget must be returned for the lifetime of
     *         the panel. The panel owns it: Orcinus puts it into the dock widget, takes it out
     *         again before destroying the panel, and expects the panel to delete the widget in
     *         its destructor.
     */
    virtual QWidget *widget() = 0;

    /**
     * Is called when the panel has become visible. The default implementation does nothing.
     */
    virtual void activate();

    /**
     * Is called when the panel has been hidden (closed, or in a tab of docks that is not shown).
     * Expensive work should be paused. The default implementation does nothing.
     */
    virtual void deactivate();

private:
    const std::unique_ptr<PanelPrivate> d;
};

}

#endif
