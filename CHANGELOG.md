<!--
SPDX-FileCopyrightText: 2026 Orcinus contributors
SPDX-License-Identifier: CC-BY-SA-4.0
-->

# Changelog

All notable changes to Orcinus. Orcinus is based on KDE Dolphin and follows its development;
changes that come from Dolphin itself are not listed here. Versions follow
[semantic versioning](https://semver.org/).

## Unreleased

### Behavior

- *View → General → Open newly created folders* (off by default): after *Create New → Folder*,
  the view goes into the new folder instead of selecting it (#30).
- *View → General → Pasting: Rename copies in their own folder automatically* (off by default):
  copies pasted into the folder they come from, and *Duplicate*, get the first free name from a
  name template (default ` (#)`, e.g. `_####` or `.bak##`; before the extension or after the
  whole name) instead of the "File Already Exists" dialog (#31).

### Panels

- *Position Panel* in the context menu of a panel moves it to the left, right or bottom side, also
  with locked panels. *Detached* makes it a window of its own; *View → Show Panels → Position
  Panels* has all panels, also those of plugins (#10).
- *Settings → Panels* is a page of its own with all panels, their positions and options. *Configure
  Panel…* in the context menu of a panel opens it there. The AI panels and the panels of plugins now
  have a context menu, and the one of the Terminal panel has the entries for the panel.
- The tabs of the AI Canvas are on the left side, where they need less room; *Settings → Panels → AI
  Canvas → Tabs* moves them to the top (as before) or to the right side.

### Plugins

- *Settings → Plugins* switches view plugins and plugin modules on and off (#35).
- Plugins can have settings: those of the plugin on the page *Plugins*, next to the list, and the
  options of its panels on the page *Panels* (#35).
- Plugin modules (`orcinus/plugins`) can add panels, window actions with a menu of their own,
  and a version control plugin. The plugin API is a preview (0.5): with
  `-DWHALE_INSTALL_PLUGIN_SDK=ON` Orcinus installs headers and the CMake package
  `OrcinusPlugins`; plugins must be built for the exact Orcinus version (#35).
- Plugins can show items in the file view where they are: it expands the folders down to them, and
  can collapse those folders again later. The Git panel uses this to link its list of changes with
  the file view (#41).
- The settings of a plugin are shown in tabs, one per page of the plugin (#35).
- Plugins can offer tools to the AI agent. *Settings → Plugins → AI Tools* sets each one to *Can
  use*, *Ask* or *Do not use*; by default the agent asks before anything that changes something,
  and Orcinus asks in the conversation with the tool's arguments in sight. Plugins can also put a
  request into the input of the AI panel, which the user sends (#35).

### AI support

- *AI Support → Memory → Reopen the last conversation at startup* (on for new users, off for
  existing ones): after a restart the AI panel shows the last conversation, and the next message
  continues it. If Orcinus was closed while the agent worked, the panel offers *Continue*.
- A conversation is continued in one window only; another window shows it and says so.
- The actions of plugins in the menus (e.g. *Git → Push*) are no longer available to the agent;
  plugins offer tools for it instead.

### Display

- With previews on and small icons (16 and 22 px), a local folder that has no preview but is not
  empty is shown with the filled folder icon, like the folders with previews next to it; only
  empty folders keep the outline (#33).
- *Interface → Previews → Folders: Don't show folder previews for small icons* (off by default):
  at 16 and 22 px folders get no preview, which is too small to show anything; non-empty folders
  show the filled folder icon instead. File previews and larger sizes are not affected (#37).
- Previews appear faster in the Compact and Details view: with the tints or names of expanded
  folders switched on (the default), each single preview repainted the entire view.
- The previews of files are there at once when a folder is entered again: they are kept in memory
  (up to 128 MiB) instead of being loaded from disk one by one each time.
- Previews that arrive shortly after each other are shown together. Before, only one appeared per
  screen refresh, so a folder with many files took seconds even with all thumbnails cached.
- Linked views: expanding or collapsing a folder in one view no longer changes the other view, as
  long as the same items stay selected (#40).
- Canvas tools can hand work to the AI agent (`orcinus.askAgent()`): the request waits in the AI
  Assistant panel until you send, edit or discard it.

## 1.0.0-beta.1 (2026-12-08)

The first beta of 1.0. From 1.0 on, settings and action names stay stable (renames only with
a migration); the view plugin API stays internal. Based on Dolphin's development state of
2026-12-05 (27.03), which brings the Columns view and Dolphin's own fixes.

### AI support

- An *AI Assistant* panel that talks to an AI agent running on your computer (Claude Code,
  Codex, OpenCode or any other agent that speaks the Agent Client Protocol). The agent sees the
  folder and selection of the active view, can open folders, select files, run the window's
  actions and change a set of settings and profiles. Orcinus itself calls no AI service; nothing is set up by default, and a disclaimer
  explains the risks before the first use.
- Agents start in their most restrictive mode and ask in the conversation before they do more;
  optionally they may run single commands as administrator through `pkexec`.
- Conversations are saved, can be continued, renamed and exported as PDF, Markdown or text.
  Agents answer in Orcinus' language or one of your choice.
- Memory: short notes for all folders or one folder that every agent gets; the agent proposes
  them, or keeps them itself, or you write them with `/remember`.
- Slash commands of the agent and of Orcinus with completion, the model's context use, tokens
  and cost, and suggestions to start a conversation with.
- Local models: Orcinus finds the models of LM Studio and Strata, adds one as an agent in a few
  clicks, loads it when a conversation needs it and frees the graphics memory afterwards.
- The *AI Canvas* panel shows what the agent made or found (images, videos, sounds, texts,
  before/after comparisons) and hosts small tools the agent builds on request (Qt Quick, with an
  optional Python program). Example tool: *Photo Triage*. A tool's program starts only after you
  confirm it.

### Views

- The Columns view (Miller columns) from Dolphin's development version is a fourth view mode,
  also in profiles; linked views and the built-in viewer work with it.
- Information density: the space above and below the items (and between the Compact columns)
  per view mode, Normal (Dolphin's), Compact, Very compact or Custom (padding and line height).
  New users start with Compact. Also an element of profiles.

### Toolbars

- Bar density: Normal (Dolphin's), Compact or Very compact for the toolbars, location bars,
  filter bar and status bar; the two top bars shrink from 94 to 78 or 61 pixels. New users start
  with Compact. Also an element of profiles.
- The arrows of the split button point the way the view moves: `<<` opens the second view,
  `>>` closes it.

### Profiles

- A startup profile, applied to every new window, and profiles can remember the window size.
- Applying a profile hides panels the profile does not know.

### Handbook

- An Orcinus handbook (*Help → Orcinus Handbook*): Dolphin's handbook plus twelve chapters on
  what Orcinus adds, with screenshots.

### Smaller changes

- *File → Recent Folders* lists the folders visited recently, from all windows.
- Files copied or moved from FAT, NTFS or exFAT drives lose the executable bit those file systems
  fake, unless they are programs or scripts.
- About Orcinus credits Orcinus' authors next to Dolphin's.

### Fixes

- Crashes: when a preview job timed out with KIO before 6.25, when the paste action was updated
  before the window had a view, when "View License" was opened in the AI disclaimer, and when a
  Columns view was destroyed.
- The version control plugin of a repository is no longer used for folders outside it that only
  share the path prefix.
- The "View Settings" menu stays a popup of its own window.
- Viewer: neighbouring images are preloaded within Qt's default memory limit, and a cached image
  is shown sharp after moving to a screen with another scale.

## 0.1.0 (2026-11-11)

The first release, an alpha: usable every day, but rough edges remain, and until 1.0 settings,
action names and the internal plugin API may still change (settings are migrated where
possible). Compared to Dolphin 27.03 (development state), Orcinus adds:

### Identity

- Installs and runs next to Dolphin: own application ID, executable, configuration, D-Bus names
  and translation domain. Places, trash, service menus and per-folder view properties stay
  shared with Dolphin. Does not need a Dolphin package; Dolphin's version control plugins are
  used when they are installed.
- "Show in folder" from other applications stays with Dolphin in this release.

### Toolbars

- A toolbar for every file view with its own Back, Forward, Up, Reload, view settings and more,
  acting only on its own view; configured in Configure Toolbars ("File View Toolbar").
- A location bar for every file view, in its toolbar; it wraps into a second row when the view
  is narrow.
- A shorter main toolbar for new users: profiles, menu bar and menu button. Existing toolbars
  are kept as they are.
- The menu bar can be placed in a toolbar and turns into a menu button when space runs out.

### Split view

- Each view keeps its own view mode and settings, also after a restart; the start-up split can be
  "as last used", "always" or "never".
- Linked views: both views go to the same folder and select the same items.
- Quick buttons to open and close the second view; the right view can be moved to a tab or
  window.

### Views

- View plugins, starting with the Cushion Treemap, which shows the space used below a folder.
- "Show flat (no folders)": the files of all subfolders in one list.
- Expandable folders in the Compact view, and Alt+click or `*` to expand a whole branch.
- Colored backgrounds and folder names for expanded folders in the Compact and Details views.

### Profiles

- A profile switches the whole look of a window at once: one or two views, view modes, toolbars,
  panels, filter bars and the status bar. Profiles are saved, given shortcuts and managed on a
  settings page of their own.
- New users get six profiles (Compact, Dual Compact, Details, Dual Details, Images Only, Locked
  Cushion Map) and start with Compact.

### Viewer

- A built-in full-screen viewer for images and, with libmpv, videos: opens like any file, the
  selection in the view follows it, zoom, preloading, animated images, video controls.

### Highlighting

- File names can be colored and styled by rules: executable files, symbolic links, MIME types
  and name patterns, for files, folders or both.

### Defaults for new users

- File name highlighting is on; the filter bar is shown, the status bar spans the full width
  with the zoom slider. Existing settings are kept.

### Smaller changes

- The filter keeps its text when changing folders by default, and can apply to files only,
  folders only, or both. Glob patterns can list several patterns (`*.jpg *.png`).
- Optional: drag files from anywhere in a Details row.
- Optional: always follow symbolic links to their target.
- Scripts can run in a terminal, also minimized.
- Translations of Orcinus' own strings in German (reviewed), French, Spanish, Italian, Brazilian
  Portuguese, Polish, Russian, Simplified Chinese and Japanese (machine translations, not yet
  reviewed); everything else uses Dolphin's translations.
