# Plan: stable plugin API (#35) with the Git plugin (#18) as first consumer

Status: reviewed 2026-12-10, decisions below; P1, P2 done; P3 sub-plan accepted 2026-12-11. Branch `dev-2.0`, milestone 2.0.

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
*Decided 2026-12-19:* two optional interfaces instead of one. Settings of the **plugin** (large; for
Git: commit, diff program, LFS, pull/push, overlays, context menu) are on the page
*Plugins*, next to the list (changed the same day; first they were a window of their own). Settings of one **panel** (small; only what concerns the look and behavior of that panel)
appear below its position on the page *Panels*. Both link to each other. Orcinus does
Apply/Cancel/Defaults for both.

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

## P3 sub-plan (draft 2026-12-11, for review)

P3 turns D3, D4 and D8 into code. Orcinus first (P3a–P3f), then `orcinus-git` (G1–G5), each step
one commit with tests, both builds green. API version 0.1 → 0.2 (preview, exact match).

### Shape of the API (proposal)

- **One namespace for new plugins: `orcinus/plugins`.** One module, one JSON (`X-Orcinus-PluginApi`),
  one enable switch. Its `KPluginFactory` may register several classes; the host asks it for what
  it supports: `create<Orcinus::WindowPlugin>()` and `create<KVersionControlPlugin>()`. So
  `orcinus-git` is a single module that provides the overlays/context menu (D2a) *and* the
  workbench. `orcinus/vcs` (P2) and `orcinus/views` keep working unchanged.
- **`Orcinus::WindowPlugin`** (from the factory, once per process):
  `virtual WindowExtension *createExtension(WindowContext *context, QObject *parent) = 0;`
- **`Orcinus::WindowExtension`** (one per main window, owned by the host, d-pointer):
  - `virtual QList<PanelInfo> panels() const;` + `virtual Panel *createPanel(const QString &id, QWidget *parent);`
    `PanelInfo` = id, title, icon, default dock area, default shortcut.
  - `virtual QList<QAction *> actions() const;`: action IDs from `objectName()`, registered in the
    window's `KActionCollection` as `plugin_<pluginId>_<id>`, so shortcuts and *Configure Toolbars*
    work. `virtual QString menuTitle() const;`: if not empty, these actions also form one top-level
    menu (before *Settings*), only while the plugin is enabled. The extension keeps its actions'
    enabled state itself, from the context's signals.
- **`Orcinus::Panel`** (`QObject`, like `View`): `widget()`, `activate()`/`deactivate()` when the dock is
  shown/hidden. The host creates the `DolphinDockWidget` (object name `plugin_<pluginId>_<panelId>`,
  so the window state remembers it), the *Panels* menu entry and the lock-layout handling.
- **`Orcinus::WindowContext`** (small, D3): `url()` and `selectedItems()` of the active view, with
  `urlChanged`/`selectionChanged` (also when the active split view changes); `openUrl(url, Target)`
  (current view / new tab / other view); `selectItems(urls)`; `refreshItemStates()` (re-asks the
  version control plugins, e.g. after a commit); `window()` as dialog parent; `fileOperations()`.
- **Enabling (D8):** new settings page *Plugins* with `KPluginWidget` (KCMUtils, already linked)
  for `orcinus/plugins` and `orcinus/views` (name, description, version, author, checkbox; config
  group `[Plugins]`, `<id>Enabled`). Version control plugins of an `orcinus/plugins` module follow
  this switch, no longer *Context Menu*; Dolphin's `dolphin/vcs` plugins stay on the *Context Menu*
  page as in Dolphin. Changes apply after a restart (no unloading at runtime, see "Not goals"); the
  page says so.

### Orcinus steps

- **P3a – Plugin loading + Plugins page.** Namespace `orcinus/plugins`, version check
  (`isApiVersionCompatible()`), `WindowPlugin` base, plugin registry (load once, keep the
  factories), *Plugins* page, view plugins can be disabled. Test plugins `orcinus_testplugin`
  (in `src/tests`), test: found/skipped by version/disabled.
- **P3b – `WindowContext` + `WindowExtension`.** Implementation over `DolphinMainWindow` (active
  container, split view switch), one extension per window, destroyed with the window. Test:
  context follows URL/selection/active split side; `openUrl`, `selectItems`.
- **P3c – Panels.** Dock creation, *Panels* menu, saved window state, lock layout, `activate()`.
  Test: panel appears, toggles, state restored in a second window.
- **P3d – Actions + menu.** Action collection registration, top-level menu, also in the menu bar
  as toolbar element / burger menu (`src/whale/menubar`). Test: shortcut configurable, menu
  present only with an enabled plugin, toolbar can hold the action.
- **P3e – Version control from `orcinus/plugins`.** `VersionControlObserver` also takes
  `KVersionControlPlugin`s from enabled `orcinus/plugins` modules (precedence as P2:
  `orcinus/plugins` = `orcinus/vcs` > `dolphin/vcs` for the same `fileName()`).
  `refreshItemStates()` wired. Test with a combined test module.
- **P3f – SDK + docs.** Headers/CMake package include the new classes; example
  `src/pluginapi/examples/hellopanel` (panel + action) built out of tree in ctest; API 0.2;
  `docs/orcinus-vs-dolphin.md` §4.1, CHANGELOG.

### `orcinus-git` steps

- **G1 – Move to `orcinus/plugins`.** One module: factory registers `GitPlugin`
  (`KVersionControlPlugin`) and `GitWindowPlugin`; README: enable under *Plugins*.
- **G2 – *Git* menu: Fetch, Pull, Push.** As `KJob`s (progress + cancel via KUiServer), enabled only
  inside a repository; errors with git's output in a dialog; afterwards `refreshItemStates()`.
- **G3 – Workbench panel.** Branch, upstream ahead/behind, changed files (staged/unstaged/untracked;
  activating one selects it in the view), last 20 commits. Refresh on `KDirWatch` of `.git/HEAD`,
  `.git/index`, refs, and after own actions.
- **G4 – Branches.** Switch/create/delete in the menu (submenu) and in the panel; refused with
  local changes that would be lost (git's own check, message shown).
- **G5 – Commit dialog with diff.** File list with check boxes (staged = checked), diff of the
  current file as coloured plain text (+/-/hunk lines), message with summary-line hint, *Amend*.

### Decisions for P3 (recommendation first)

- **E1** One combined module in `orcinus/plugins` (recommended) vs. two modules (vcs + workbench)
  with two switches.
- **E2** One `WindowExtension` per window holding panels and actions (recommended) vs. separate
  `PanelPlugin` and `ActionProvider` objects (closer to D3/D4 wording, more classes).
- **E3** Enabling changes take effect after a restart (recommended) vs. live.
- **E4** Plugins enabled by default once installed (`"EnabledByDefault": true` in their JSON;
  installing is already the user's choice) (recommended) vs. off until enabled.
- **E5** Commit dialog diff as coloured plain text (recommended) vs. KTextEditor/side-by-side.

Decisions (user, 2026-12-11): E1–E5 as recommended. Orcinus side P3a–P3f first, then a joint
review of the interface before the `orcinus-git` steps G1–G5.
Changed 2026-12-12 (user): the joint review comes after G5, before the freeze (P5).

### P3 progress (2026-12-11)

P3a–P3f done on `dev-2.0` (Orcinus side), API 0.2. Notes for the interface review:
- `WindowContext` has no `fileOperations()` yet: `Orcinus::FileOperations` belongs to one view
  (`DolphinViewBridge`); the Git plugin does not need it so far.
- Registering an action in the window's `KActionCollection` renames it
  (`objectName()` = `plugin_<pluginId>_<id>`); documented in `WindowExtension::actions()`.
- `OpenTarget::OtherView` keeps the active view (Dolphin would activate the new half).
- Panels are created lazily, on the first show (show/hide events of the dock, not
  `QDockWidget::visibilityChanged`, which reports a dock shown before its first layout as invisible).
- View plugins without `"EnabledByDefault": true` in their metadata are now off by default
  (KPluginMetaData semantics); the in-tree ones have it.
- Plugin menus are inserted into the menu bar after `setupGUI()` (and again after `createGUI()`);
  the hamburger menu is not checked yet.

### G progress

- G1 done 2026-12-12: one module in `orcinus/plugins`, `GitPlugin` + `GitWindowPlugin` (its extension
  is still empty). Checked in an offscreen Orcinus: on by default, the *Plugins* switch works.
- G2 done 2026-12-12: *Git* menu with Fetch, Pull, Push (`GitJob`, `GitOperations`,
  `GitWindowExtension`). Checked in an offscreen Orcinus: menu, enabled state, pull, status message.
  After a job the plugin refreshes the views of all windows itself (`itemVersionsChanged()` of its
  `KVersionControlPlugin`s) instead of `refreshItemStates()`, which covers one window.
- G3-G5 done 2026-12-13 in one commit: workbench panel (`GitPanel`), `BranchMenu` (menu and panel),
  commit dialog with diff, staged parts, amend, concluding a merge. Beyond the plan: *Commit…* also in
  the *Git* menu and the panel. Left out: resolving conflicts, continuing or aborting a rebase.
  Next: the user's GUI test, then the interface review.

- Settings (P4/D5) done 2026-12-19, API 0.3: `Orcinus::SettingsPage` (widget with `apply()`,
  `restoreDefaults()`, `changed()`), `WindowPlugin::hasSettings()`/`createSettingsPage()`,
  `WindowExtension::createPanelSettingsPage()`. `orcinus-git` uses both. View plugins have no settings
  pages yet (the treemap keeps its options in its own toolbar).

Findings for the interface review after G5:
- The SDK package did not name the namespace `orcinus/plugins`; added as `ORCINUS_PLUGIN_NAMESPACE`.
- There is no `<Orcinus/Version>` header next to `<orcinus/version.h>`, unlike for the classes.
- A plugin whose metadata comes from a `.json.in` keeps the old metadata (and API version) after a
  change: AUTOMOC does not track the file. `orcinus-git` sets `AUTOMOC_DEPEND_FILTERS` and
  `OBJECT_DEPENDS` itself; the SDK could offer a CMake function (configure, add, install) instead.
- The example plugins state an `Id` in their JSON, which KCoreAddons warns about.
- `WindowContext` cannot show a message in the status bar. `orcinus-git` sends it through its
  `KVersionControlPlugin` (`operationCompletedMessage()`); a plugin without one has no way.
- `WindowContext::url()` is the path as shown, maybe through a symbolic link; document it.
- A panel cannot tell whether the window is active, or that files in the view changed; `orcinus-git`
  uses `applicationStateChanged()` and its `KVersionControlPlugin` (`beginRetrieval()`).
- The dev MCP triggers only a fixed list of actions, so it cannot test the actions of plugins.

## P4: plugins and the AI panel (API 0.4, approved by the user 2026-12-21)

Before: the AI's MCP channel has a fixed tool list (`windowToolNames()`); plugin actions are
blocked for agents since 4bd372ea9 (`Access::Plugin`).

### A. Plugins offer tools to the AI
- `Orcinus::AiToolInfo` (value class): id, title, description (English, for the agent), JSON
  schema properties + required, kind `Read` / `LocalChange` / `Remote`, optional stricter default.
- `WindowExtension::aiTools()` + `callAiTool(id, arguments, AiToolCall *call)`: asynchronous;
  the plugin finishes the call later (`call->finish(result)` / `call->fail(message)`), so pushes
  and the user's confirmation do not block the window.
- Orcinus names them `<pluginId>__<id>`, so they neither collide nor pose as Orcinus' tools; the
  description names the plugin; annotations `readOnlyHint` / `destructiveHint` / `openWorldHint`.
- Three permission levels per tool: "Can use", "Ask", "Do not use".
  - Do not use: not in `tools/list` at all.
  - Ask: Orcinus asks in the AI panel itself (plugin, tool, arguments), even if the agent did not:
    "Allow Once", "Always Allow" (sets the tool to Can use), "Deny". The agent's own permission
    request for these tools is answered with allow_once (as for Orcinus' tools).
  - Defaults (user 2026-12-21): Read → Can use; LocalChange and Remote → Ask. A plugin may only
    propose a stricter default (e.g. Do not use for a force push).
- Settings on the page "Plugins", per plugin: one row "AI tools" with the three levels for all
  tools ("Mixed" when they differ), and a collapsible "Details" with each tool: title, kind,
  level. Mockup before building it.
- Tool list changes (plugin off, level changed): `notifications/tools/list_changed` if the
  agent supports it, else from the next conversation.

### B. Plugins talk to the AI
- `WindowContext::isAiAvailable()` + `askAi(prompt)` (done: no separate object and no
  availability signal; the AI panel exists for the window's lifetime). askAi() never sends:
  it shows the AI panel and puts the text into the input field (appended if the user already
  typed something); the user completes and sends it (user 2026-12-21).
- The plugin does not see the answer; the way back is the tools of A.

### C. orcinus-git as the first user (G6)
- Read: status, diff (length limit), log, branches, lfs_status.
- LocalChange: stage/unstage, commit, branch_create/switch, lfs_track.
- Remote: fetch, pull, push, lfs_lock/lfs_unlock.
- Button "Suggest Message" in the commit window and the panel, through B.

### Steps (one commit each, with tests, both builds green)
- P4a: API `AiToolInfo`, `AiToolCall`, `aiTools()`/`callAiTool()`, API 0.4, test plugin with a Read
  and a LocalChange tool.
- P4b: asynchronous tool calls in `WhaleAiMcpServer`; plugin tools listed and called with prefix.
- P4c: permission levels, asking in the panel, settings with "Details" (mockup first).
- P4d: `WindowContext::isAiAvailable()` / `askAi()`.

### P4 progress
- P4a b5eb5a6c5, P4b 031ee95aa, P4c e23249ab3 (settings in tabs: `createSettingsPages()`, user's
  idea 2026-12-21; questions reuse the transcript's permission requests), P4d next commit.
- API 0.5 (#41, 2026-12-22): `WindowContext::revealItems(urls, Reveal)`: selects items in subfolders
  by expanding (falls back to going to the folder); `ExpandAndCollapse` closes what earlier calls
  opened. `WhaleItemRevealer`, one per DolphinView. First user: the link of the Git panel.
- G6: orcinus-git tools + "Suggest Message".
- Docs: handbook (AI, plugins), docs/orcinus-vs-dolphin.md, CHANGELOG, notes for the interface review.
