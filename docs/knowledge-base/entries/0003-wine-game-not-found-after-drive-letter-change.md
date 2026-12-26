---
id: 0003
title: Battle.net (Wine/Proton) no longer finds installed games after a disk was added
tags: [gaming, wine, proton, lutris, battlenet, storage, drive-letters]
applies_to: Battle.net in a Wine/Proton prefix (Lutris, umu, Bottles, Steam non-Steam game) with games on a second disk
requires_root: no
risk: low
status: verified
---

<!--
SPDX-FileCopyrightText: 2026 Orcinus contributors
SPDX-License-Identifier: CC-BY-SA-4.0
-->

## Symptoms

- "My game is gone in Battle.net, it only says *Install*, but the files are still on the disk."
- "Locate game" / "Spiel finden" fails with *"This folder does not contain a current version of
  the game"* (code `BLZBNTAGT00000AF0`), even when pointing at the correct folder.
- Often happens right after adding or removing a disk (new SSD, USB drive at boot), or after
  changing mount points. The game disk shows up under a different drive letter in Wine's
  file dialog (e.g. `F:` instead of `E:`).

## Diagnosis

```bash
P=<wine prefix>                       # e.g. ~/Games/battlenet
ls -la "$P/dosdevices/"               # x:  -> mount point,  x:: -> block device
lsblk -o NAME,SIZE,FSTYPE,LABEL,MOUNTPOINTS
# Path the game itself expects (first strings are install paths):
strings "<game folder>/.product.db" | grep -E '^[A-Z]:/'
# What the Battle.net agent currently knows:
strings "$P/drive_c/ProgramData/Battle.net/Agent/product.db" | grep -E ':/'
# Agent log: register attempts and errors
grep -a -A6 'POST /register' "$P"/drive_c/ProgramData/Battle.net/Agent/Agent.*/Logs/Agent-*.log | tail -30
```

Indicators:
- The game's `.product.db` / `Battle.net.config` reference e.g. `E:/...`, but `dosdevices/e:` is
  missing and the game disk is mapped to another letter.
- `x::` links point to stale device names (`/dev/sdb1` is now a different disk).
- The agent's `product.db` contains no install entry with a game path any more (only
  `agent` and `battle.net`), and `/register` answers `"error": 2800`.

## Cause

1. Linux block device names (`sda`, `sdb`, ...) are not stable; adding a disk can shift them.
2. Wine's mount manager binds drive letters to **devices** via the `x::` symlinks in
   `dosdevices/`. When the game disk's device name changes, Wine assigns it a new letter on the
   next start and removes manually created letters that conflict with the old device mapping.
3. The Battle.net agent starts, cannot find the games under the old drive letter and **removes
   them from its own install database** (`ProgramData/Battle.net/Agent/product.db`).
4. After that, "Locate game" and the game folder's own launcher both fail (`/register` error
   2800) even once the drive letter is correct again – the agent no longer accepts the existing
   install by itself.

## Fix

### 1. Restore the drive letter (prefix must not be running)

```bash
wineserver -k                     # use the wineserver of the Wine/Proton build the prefix uses,
                                  # with WINEPREFIX set; or quit Battle.net fully
cd "$P/dosdevices"
rm f: f::                         # the wrongly assigned letter (check first!)
ln -sfn /dev/<game partition> e:: # device link -> letter the game expects
ln -sfn /mnt/<game mount> e:      # mount point link
```

Start Battle.net once and confirm the disk appears as the expected letter in "Locate game".
If the game is found now, stop here.

### 2. Re-register the games in the agent database (if still "Install")

The game folder's `.product.db` has the same protobuf format (`Database`, field 1 = repeated
`ProductInstall`) as the agent's `product.db` and still contains the install entries. Insert them:

```python
# merge.py <agent product.db> <game folder .product.db> <output>
import sys
def varint(b, i):
    r = s = 0
    while True:
        c = b[i]; i += 1; r |= (c & 0x7f) << s; s += 7
        if c < 0x80: return r, i
def fields(b):
    i, out = 0, []
    while i < len(b):
        st = i; k, i = varint(b, i); f, w = k >> 3, k & 7
        if w == 0: _, i = varint(b, i)
        elif w == 2: l, i = varint(b, i); i += l
        elif w == 1: i += 8
        elif w == 5: i += 4
        else: raise ValueError(w)
        out.append((f, st, i))
    return out
a = open(sys.argv[1], 'rb').read(); g = open(sys.argv[2], 'rb').read()
assert all(f == 1 for f, _, _ in fields(g)), "unexpected game .product.db layout"
cut = max(e for f, _, e in fields(a) if f == 1)
open(sys.argv[3], 'wb').write(a[:cut] + g + a[cut:])
```

```bash
# Battle.net fully closed (wineserver -k), then:
A="$P/drive_c/ProgramData/Battle.net/Agent"
cp -p "$A/product.db" "$A/product.db.bak"
python3 -I merge.py "$A/product.db.bak" "<game folder>/.product.db" /tmp/product.db.merged
cp /tmp/product.db.merged "$A/product.db"
```

Start Battle.net: the games show *Play* or a small *Update* instead of *Install*.

### Permanent

SATA device names (`sda`/`sdb`) can change on **every boot**, not only when a disk is added, so
re-pointing `e::` to the new device name only holds until the next swap. Robust setup:

- Make the letter **static**: keep `e: -> /mnt/<game mount>` but **no** `e::` device link, so
  Wine's mount manager has no device to unbind it from.
- Run a pre-launch script before every start (Lutris: *System options → Pre-launch script*,
  with "wait for pre-launch script" enabled) that, only when no process of the prefix runs:
  1. removes `e::` and restores `e:` if needed,
  2. removes other letters (and their `x::` links) that Wine auto-assigned to the same mount,
  3. checks whether the agent `product.db` still contains the game path and, if not, backs it
     up and merges the entries from the game folder's `.product.db` (script above).
- Keep a copy of the working agent `product.db` outside the prefix.

## Risks and revert

- Low: no game data is touched; only symlinks in the prefix and the agent's database.
- Revert drive letters by restoring the old symlinks; revert the database by copying
  `product.db.bak` back while Battle.net is closed.
- If Battle.net is running while `product.db` is replaced, the agent overwrites it on exit.

## Wizard notes

- Check first that the game folder really exists and is intact (`.build.info`, `Data/`,
  `_retail_/` etc.) – never offer a re-download as the first step (tens of GB).
- Compare the drive letter in the game's `.product.db` with `dosdevices/`; that mismatch is the
  root cause, fix it before anything else.
- Before replacing `product.db`, make sure no process of that prefix is running
  (`wineserver -k` with the matching Wine build; Lutris/umu "Run EXE" sessions wait for the
  running wineserver and can start late).
- Do not touch `x::` links of other prefixes; do not delete the user's downloads or game folder.
- Tell the user to expect a short verify/update after re-registering.

## Verified data point

Kubuntu, Lutris + umu + GE-Proton, WoW (4 game versions) on an NTFS disk. A new SATA SSD shifted
`sdb1` → `sda1`; Wine remapped the game disk from `E:` to `F:`, the agent dropped all four games.
Re-creating `E:` alone was not enough (`/register` error 2800). After merging the entries from the
game folder's `.product.db`, Battle.net found all versions and only applied a small patch.
Two weeks later a reboot swapped the device names back and the problem returned, which led to the
static-letter + pre-launch-script setup above (re-check pending after the next reboot).
