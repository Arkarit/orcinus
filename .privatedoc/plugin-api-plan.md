# Plan: stable plugin API (#35) with the Git plugin (#18) as first consumer

Status: reviewed 2026-12-10, decisions below; P1 in progress. Branch `dev-2.0`, milestone 2.0.

## Goal

A public plugin API that third parties can build against and that stays compatible within a
major version. It is developed together with an external plugin, `orcinus-git`
(github.com/Arkarit/orcinus-git, GPL-2.0-or-later), so every extension point is proven by real
use before it is frozen. The backup workbench (#34) is the second consumer to keep in mind; it
needs much of the same (status per item, a workbench panel, compare, actions on the selection).

Not goals: plugins in other languages or scripting; sandboxing plugins; unloading plugins at
runtime; a plugin store.

## Starting point (API 10, internal)

- `liborcinusviewapi` (private libdir, no headers, no CMake package), view plugins only:
  `WhaleViewPlugin`, `WhaleView`, `WhaleViewContext`, `WhaleViewCapabilities`, `WhaleSelection`,
  `WhaleItemList`, services `WhalePreviewProvider`, `WhaleTreeScanner`, `WhaleFileOperations`.
  Only Qt and KF types (boundary test `whale_view_api_boundary`). d-pointers already exist.
- Plugins: `KPluginMetaData::findPlugins("orcinus/views")`, JSON key `X-Orcinus-ViewApiVersion`,
  exact match. Reference plugin: Cushion Treemap (in tree).
- Version control: Dolphin's public `KVersionControlPlugin` (`libdolphinvcs`, Orcinus ships a private
  copy under Dolphin's SONAME, B2). `VersionControlObserver` loads `dolphin/vcs` plugins enabled in
  `VersionControlSettings::enabledPlugins()`; one plugin per repository root
  (`fileName()` = `.git`). It already gives overlays (item states), context menu actions for
  versioned and unversioned items, and messages for the status bar.
- Panels (`Panel` subclasses) and their dock widgets are hard-wired in `DolphinMainWindow`.
- Menus/toolbars: KXMLGUI (`dolphinui.rc`), one `KActionCollection` per window.

## What the Git plugin needs (from #18)

| Need | Extension point | Exists? |
|---|---|---|
| Status per file (modified, added, conflict, ignored…) as overlays | item states | yes: `KVersionControlPlugin::itemVersion()` |
| Context menu actions on the selection (commit, add, revert, log, diff) | item actions | yes: `versionControlActions()` |
| Window actions with shortcuts, in a menu and in toolbars (Pull, Push, Branch switch) | window actions | **no** |
| A workbench: changed files list, branch, ahead/behind, last commits | panel | **no** |
| Commit dialog with file check boxes and diff | own `QDialog` | plugin-side; needs the parent window only |
| Settings (global and per repository) | settings page | **no** |
| Show a file, open a folder, select items, refresh after a commit | host services | partly (view context only) |
| Long operations with progress and cancel (pull, push) | `KJob` + KUiServer | plugin-side (KF) |

## Decisions to make (with recommendation)

**D1 – Public names.** Namespace `Orcinus`, classes without prefix: `Orcinus::ViewPlugin`,
`Orcinus::View`, `Orcinus::ViewContext`, … Headers under `include/Orcinus/` (`#include
<Orcinus/View>` via `ecm_generate_headers`). Library `liborcinusplugins` (one library for all
plugin kinds, SOVERSION = API major). Internal code keeps `Whale*` where it is not public.
*Recommendation:* yes; rename once in P1, before any external code exists.

**D2 – Status and item actions: reuse `KVersionControlPlugin`?**
- (a) Yes: `orcinus-git` implements `KVersionControlPlugin`. Proven path (overlays, actions, the
  same as Dolphin's Git plugin), no new API for it. Cost: the plugin builds against Dolphin's
  header (`<Dolphin/KVersionControlPlugin>`), which Orcinus would then install with its own copy of
  the library (same ABI; it is Dolphin's public, stable plugin API).
- (b) No: an own status API in `Orcinus::`. More freedom (e.g. async states, more state kinds), but
  a second mechanism next to Dolphin's, and overlays/actions must be rebuilt.
*Recommendation:* (a) for 2.0. The plugin is installed in an own namespace `orcinus/vcs` (so Dolphin
never loads it); Orcinus loads `orcinus/vcs` and `dolphin/vcs`, and for the same `fileName()` an
`orcinus/vcs` plugin wins. That also solves the conflict with the system `fileviewgitplugin` noted
in #18. The workbench parts (D3–D5) connect to the same plugin object through the plugin's own
code (one plugin library may provide several factories).

**D3 – Panels.** `Orcinus::PanelPlugin` → `Orcinus::Panel` (a `QObject` with `widget()`, like
`View`), shown as a dock widget with the usual *Panels* menu entry and shortcut. Gets a
`Orcinus::WindowContext`: the active view's URL and selection with change signals, `openUrl()`,
`selectItems()`, `showItemInfo()`, `fileOperations()`, the parent window for dialogs.
*Recommendation:* yes; `WindowContext` is the main new piece and must be small.

**D4 – Window actions.** A plugin registers `QAction`s with an ID in the window's action collection
(shortcuts, *Configure Toolbars*, Configure Shortcuts work for free) plus a menu placement: an
own top-level menu per plugin (e.g. *Git*), created only while the plugin is enabled, never in
Dolphin's existing menus. Enabled state follows the context (e.g. inside a repository).
*Recommendation:* yes, via a small `Orcinus::ActionProvider` interface; no KXMLGUI rc files from
plugins (merging foreign rc files is fragile with Orcinus' per-view toolbars).

**D5 – Settings pages.** `Orcinus::SettingsPagePlugin` adds a page to the settings dialog
(apply/defaults/changed like `SettingsPageBase`). Per-repository settings stay inside the plugin.
*Recommendation:* yes, late (P4); the Git plugin can start with a dialog of its own.

**D6 – Compatibility rules.** JSON key `X-Orcinus-PluginApi: "2.0"` (major.minor). Load if majors are
equal and plugin minor ≤ host minor. Within a major: only additions; new virtual methods only via
new interfaces (`QObject::qobject_cast` checks) or reserved virtuals; no change to existing
signatures; d-pointers everywhere. A major bump comes with an Orcinus major release.
*Recommendation:* as described; `X-Orcinus-ViewApiVersion` disappears with P1 (only the in-tree
treemap uses it).

**D7 – Preview phase.** Until the freeze the API is installed but marked unstable
(`ORCINUS_PLUGIN_API_UNSTABLE` must be defined by the plugin, otherwise the headers `#error`), and the
version must match exactly. External development builds against `../install-whale`.
*Recommendation:* yes; the freeze is the last step before 2.0.

**D8 – Plugin enabling.** One list in *Configure → Plugins* (all kinds, with name, description,
version, per-plugin enable). Orcinus' existing view plugin settings move there.
*Recommendation:* yes, in P3.

## Phases

- **P0 (this plan).** Review and decisions D1–D8.
- **P1 – Public preview of the existing API** (Orcinus, `dev-2.0`). Rename to `Orcinus::` (D1),
  `liborcinusplugins`, install headers + CMake package `OrcinusPlugins` (`find_package(OrcinusPlugins)`,
  target `Orcinus::Plugins`), unstable guard (D7), new version key (D6). The treemap builds against
  the installed package in a test (out-of-tree build in ctest). Install Dolphin's VCS header with the
  private `libdolphinvcs` copy (D2a). Docs §4.1 still says "unstable".
- **P2 – `orcinus-git` skeleton + status** (external repo). CMake/KF6 project, `find_package(OrcinusPlugins)`,
  REUSE, clang-format, its own README. First vertical slice: a `KVersionControlPlugin` in
  `orcinus/vcs` with states and *Commit…* (simple dialog). Orcinus side: load `orcinus/vcs`,
  precedence over `dolphin/vcs` (D2).
- **P3 – Panels, window actions, plugin settings list** (Orcinus) + **Git workbench** (external):
  `PanelPlugin`, `WindowContext`, `ActionProvider` (D3, D4, D8). Git: workbench panel (changes,
  branch, ahead/behind, recent commits), *Git* menu with Pull/Push/Fetch, branch switch/create/
  delete, commit dialog with check boxes and diff.
- **P4 – Settings pages** (D5), merge; Git settings page.
- **P5 – Freeze.** API review (what the Git plugin didn't use stays out or is marked), d-pointers and
  reserved virtuals checked, ABI check in CI (`libabigail`), API documentation (QDoc/Doxygen),
  minimal example plugin built out of tree in CI, `-dev` packages in the PPA/AUR recipes, docs §4.1
  rewritten, unstable guard removed. Then #34 can start on the frozen API.

Each phase: tests in Orcinus (ctest) for the host side, tests in `orcinus-git` for the plugin side;
both builds green; no CI on `dev-2.0` (merge into master after 1.0).

## Decisions (user, 2026-12-10)

- Plan accepted with the recommendations D1–D8.
- D2: (a), reuse `KVersionControlPlugin`, plugin in `orcinus/vcs`.
- D4: an own top-level *Git* menu is fine (only while the plugin is installed and enabled).
- `orcinus-git` is shipped separately, not with Orcinus releases.
