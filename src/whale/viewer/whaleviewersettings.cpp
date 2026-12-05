/*
 * SPDX-FileCopyrightText: 2026 Orcinus contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "whaleviewersettings.h"

#include "dolphinconfigsync.h"

#include "config-dolphin.h"

#include <KConfigGroup>
#include <KSharedConfig>

namespace
{
const QString GroupName = QStringLiteral("Viewer");
const char MimeTypesKey[] = "MimeTypes";
const char WrapAroundKey[] = "WrapAround";
const char MultiSelectionKey[] = "MultiSelection";
const char UpscaleKey[] = "Upscale";
const char SmoothZoomKey[] = "SmoothZoom";
const char VideoAutoplayKey[] = "VideoAutoplay";
const char VideoSoundKey[] = "VideoSound";
const char VideoLoopKey[] = "VideoLoop";

KConfigGroup configGroup()
{
    return KConfigGroup(KSharedConfig::openConfig(), GroupName);
}

void writeBool(const char *key, bool value)
{
    KConfigGroup viewerGroup = configGroup();
    viewerGroup.writeEntry(key, value);
    Dolphin::syncConfig(viewerGroup);
}
}

namespace WhaleViewerSettings
{
QStringList mimeTypes()
{
    QStringList defaults{QStringLiteral("image/*")};
    if (videoSupported()) {
        defaults.append(QStringLiteral("video/*"));
    }
    return configGroup().readEntry(MimeTypesKey, defaults);
}

void setMimeTypes(const QStringList &mimeTypes)
{
    KConfigGroup viewerGroup = configGroup();
    viewerGroup.writeEntry(MimeTypesKey, mimeTypes);
    Dolphin::syncConfig(viewerGroup);
}

bool videoSupported()
{
    return HAVE_MPV;
}

bool videoAutoplay()
{
    return configGroup().readEntry(VideoAutoplayKey, true);
}

void setVideoAutoplay(bool autoplay)
{
    writeBool(VideoAutoplayKey, autoplay);
}

bool videoSound()
{
    return configGroup().readEntry(VideoSoundKey, true);
}

void setVideoSound(bool sound)
{
    writeBool(VideoSoundKey, sound);
}

bool videoLoop()
{
    return configGroup().readEntry(VideoLoopKey, true);
}

void setVideoLoop(bool loop)
{
    writeBool(VideoLoopKey, loop);
}

bool wrapAround()
{
    return configGroup().readEntry(WrapAroundKey, false);
}

void setWrapAround(bool wrapAround)
{
    KConfigGroup viewerGroup = configGroup();
    viewerGroup.writeEntry(WrapAroundKey, wrapAround);
    Dolphin::syncConfig(viewerGroup);
}

bool upscale()
{
    return configGroup().readEntry(UpscaleKey, false);
}

void setUpscale(bool upscale)
{
    KConfigGroup viewerGroup = configGroup();
    viewerGroup.writeEntry(UpscaleKey, upscale);
    Dolphin::syncConfig(viewerGroup);
}

bool smoothZoom()
{
    return configGroup().readEntry(SmoothZoomKey, false);
}

void setSmoothZoom(bool smoothZoom)
{
    KConfigGroup viewerGroup = configGroup();
    viewerGroup.writeEntry(SmoothZoomKey, smoothZoom);
    Dolphin::syncConfig(viewerGroup);
}

MultiSelection multiSelection()
{
    const QString value = configGroup().readEntry(MultiSelectionKey, QString());
    return value == QLatin1String("MoveSelection") ? MultiSelection::MoveSelection : MultiSelection::KeepSelection;
}

void setMultiSelection(MultiSelection multiSelection)
{
    KConfigGroup viewerGroup = configGroup();
    if (multiSelection == MultiSelection::KeepSelection) {
        viewerGroup.deleteEntry(MultiSelectionKey);
    } else {
        viewerGroup.writeEntry(MultiSelectionKey, QStringLiteral("MoveSelection"));
    }
    Dolphin::syncConfig(viewerGroup);
}
}
