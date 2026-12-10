/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef DOLPHINVIEWADAPTER_H
#define DOLPHINVIEWADAPTER_H

#include "orcinus/view.h"

class DolphinView;

/**
 * @brief The built-in file list (DolphinView) as a Orcinus::View.
 *
 * The adapter only presents the existing DolphinView of a view area. Unlike other
 * views it does not own its widget: the DolphinView belongs to the DolphinViewContainer
 * and outlives the adapter.
 */
class DolphinViewAdapter : public Orcinus::View
{
    Q_OBJECT

public:
    DolphinViewAdapter(DolphinView *dolphinView, Orcinus::ViewContext *context, QObject *parent = nullptr);
    ~DolphinViewAdapter() override;

    QWidget *widget() override;
    Orcinus::ViewCapabilities capabilities() const override;

    /** The container replaced its DolphinView (e.g. for the columns view). */
    void setDolphinView(DolphinView *dolphinView);

private:
    DolphinView *m_dolphinView;
};

#endif
