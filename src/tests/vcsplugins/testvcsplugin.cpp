/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

// A version control plugin for VersionControlObserverTest, built twice: once for the namespace
// orcinus/vcs (TEST_VCS_ORCINUS) and once for dolphin/vcs. Both serve folders with ".testvcs".

#include "views/versioncontrol/kversioncontrolplugin.h"

#include <KPluginFactory>

#ifdef TEST_VCS_ORCINUS
#define TEST_VCS_CLASS OrcinusTestVcsPlugin
#define TEST_VCS_JSON "orcinus_testvcs.json"
#else
#define TEST_VCS_CLASS DolphinTestVcsPlugin
#define TEST_VCS_JSON "dolphin_testvcs.json"
#endif

class TEST_VCS_CLASS : public KVersionControlPlugin
{
    Q_OBJECT

public:
    TEST_VCS_CLASS(QObject *parent, const QVariantList &)
        : KVersionControlPlugin(parent)
    {
    }

    QString fileName() const override
    {
        return QStringLiteral(".testvcs");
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

K_PLUGIN_CLASS_WITH_JSON(TEST_VCS_CLASS, TEST_VCS_JSON)

#include "testvcsplugin.moc"
