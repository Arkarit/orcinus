/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef WHALEWINDOWCONTEXTIMPL_H
#define WHALEWINDOWCONTEXTIMPL_H

#include "orcinus/windowcontext.h"

class DolphinMainWindow;

/**
 * @brief The Orcinus::WindowContext of one DolphinMainWindow (#35, P3b).
 */
class WhaleWindowContextImpl : public Orcinus::WindowContext
{
    Q_OBJECT

public:
    explicit WhaleWindowContextImpl(DolphinMainWindow *window);
    ~WhaleWindowContextImpl() override;

    QUrl url() const override;
    QList<QUrl> selectedItems() const override;
    void openUrl(const QUrl &url, OpenTarget target = OpenTarget::ActiveView) override;
    void selectItems(const QList<QUrl> &urls) override;
    void revealItems(const QList<QUrl> &urls, Reveal mode = Reveal::Expand) override;
    void refreshItemStates() override;
    QWidget *window() const override;
    bool isAiAvailable() const override;
    void askAi(const QString &prompt) override;

private:
    DolphinMainWindow *const m_window;
};

#endif
