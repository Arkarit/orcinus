---
id: 0004
title: Zoom freezes when sharing a single window of a native Wayland app
tags: [wayland, xwayland, zoom, screen-sharing, pipewire, portal, kde]
applies_to: Zoom desktop client (Linux, runs via XWayland) on a Plasma Wayland session; seen with Okular, likely any native Wayland window
requires_root: no
risk: low
status: verified
---

<!--
SPDX-FileCopyrightText: 2026 Orcinus contributors
SPDX-License-Identifier: CC-BY-SA-4.0
-->

## Symptoms

- "Zoom freezes when I share my screen" – on closer look, only when sharing a **single
  window**, often a PDF viewer (Okular) or another KDE/Qt app.
- Sharing the whole screen is usually fine.
- Often starts after a Zoom update; Zoom may need to be killed afterwards.

## Diagnosis

```bash
echo "$XDG_SESSION_TYPE"                          # wayland
grep -E '^xwayland=' ~/.config/zoomus.conf        # xwayland=true -> Zoom is an X11 client
pgrep -af '/opt/zoom/ZoomWebviewHost' | grep -o 'ozone-platform=[a-z]*'   # x11
dpkg -l zoom | tail -1                            # client version
systemctl --user is-active pipewire xdg-desktop-portal
```

Ask the user which window they share. If it is a native Wayland window (most Qt6/KDE apps
and GTK4 apps on a Wayland session), the problem matches this entry. Zoom's own logs
(`~/.zoom/logs/`) usually show nothing useful.

## Cause

Zoom runs as an X11 client under XWayland. To share a single **Wayland** window it has to go
through xdg-desktop-portal and a PipeWire window stream. Zoom's implementation of that path is
fragile and changes between releases; window streams whose content changes a lot (scrolling,
zooming in a document viewer) tend to hang. Other clients (Firefox/Chromium WebRTC, OBS) use
the same portal path reliably, so the portal itself is rarely the cause.

## Fix

### Quick / temporary

- Share the **whole screen** (monitor) instead of a single window. Maximise the app or use
  full screen, and enable "Do not disturb" so notifications are not shared.
- Or join the meeting in the browser ("Join from browser") and share the window there.

### Permanent

Run the app being shared via XWayland, so Zoom can capture it as a plain X11 window. For Okular,
a separate launcher leaves the normal entry untouched:

```ini
# ~/.local/share/applications/okular-zoom.desktop
[Desktop Entry]
Type=Application
Name=Okular (for Zoom)
Comment=Runs Okular via XWayland so Zoom can share its window without freezing
Exec=env QT_QPA_PLATFORM=xcb okular %U
Icon=okular
Categories=Qt;KDE;Graphics;Office;Viewer;
MimeType=application/pdf;application/epub+zip;
Terminal=false
```

```bash
desktop-file-validate ~/.local/share/applications/okular-zoom.desktop
kbuildsycoca6
# optional: make it the default for PDFs
cp -n ~/.config/mimeapps.list ~/.config/mimeapps.list.bak
xdg-mime default okular-zoom.desktop application/pdf
xdg-mime query default application/pdf
```

For other Qt apps use `QT_QPA_PLATFORM=xcb`, for GTK apps `GDK_BACKEND=x11`, for Flatpaks
`flatpak override --user --nosocket=wayland <app-id>` (only works if the app has an X11 socket).

## Risks and revert

- Low. Under XWayland the app may look blurry with fractional scaling, and touchpad gestures
  can behave slightly differently. Without scaling there is no visible difference.
- Revert: delete the `.desktop` file; restore the PDF default with
  `xdg-mime default <previous entry> application/pdf` (query it before changing) or via
  System Settings → Default Applications → File Associations.

## Wizard notes

- Ask first: whole screen or single window, and which app. If the whole screen also freezes,
  this entry does not apply (check PipeWire/portal, GPU driver, Zoom version instead).
- Never kill Zoom without asking: the user may be in a meeting. Starting a second instance of
  the viewer under XWayland does not disturb a running meeting.
- Switching to another PDF viewer does not help if it also runs natively on Wayland; check its
  windowing backend rather than recommending a different app.
- Changing the default handler is optional; ask before doing it and record the previous value.

## Verified data point

Kubuntu (Plasma 6.6, Wayland, scale 1), Zoom 7.2.0 via XWayland, Okular 25.12 (native Wayland).
Sharing the Okular window froze Zoom repeatedly; with Okular started via `QT_QPA_PLATFORM=xcb`
(launcher set as PDF default) the freeze did not recur in the following meetings (short
observation period).
