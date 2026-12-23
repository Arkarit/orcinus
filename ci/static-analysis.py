#!/usr/bin/env python3

# SPDX-FileCopyrightText: 2026 Orcinus contributors
# SPDX-License-Identifier: GPL-2.0-or-later

"""Static analysis of Orcinus' own code (src/whale, src/pluginapi) with Clazy and clang-tidy.

    ci/static-analysis.py                 the uncommitted changes
    ci/static-analysis.py --staged        the files about to be committed (the pre-commit hook)
    ci/static-analysis.py --base master   everything changed since a revision
    ci/static-analysis.py --all           all files, all lines (minutes)
    ci/static-analysis.py --install-hook  run --staged before every commit in this clone

Except with --all, only findings on changed lines count, so old findings never block a commit.
Dolphin's code is left out on purpose: cleaning it up would only make upstream merges harder.
Needs a configured and built build directory (compile_commands.json, generated headers).

A false alarm is silenced where it is, with the reason: // NOLINT(check-name): reason
for clang-tidy, // clazy:exclude=check-name for Clazy.

Exit code: 0 nothing found, 1 findings, 2 the analysis could not be done.
"""

import argparse
import concurrent.futures
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OWN_CODE = ("src/whale/", "src/pluginapi/")
# Built by plugin authors against the installed API, not by Orcinus: not in its compile commands.
NOT_BUILT_HERE = "src/pluginapi/examples/"
HEADER_FILTER = r".*/src/(whale|pluginapi)/.*"

# Not non-pod-global-static: our file-local QString constants are cheap and harmless.
CLAZY_CHECKS = "level0,level1,no-non-pod-global-static"

TIDY_CHECKS = [
    "-*",
    "bugprone-*",
    "clang-analyzer-*",
    "performance-*",
    "cppcoreguidelines-pro-type-member-init",
    "cppcoreguidelines-virtual-class-destructor",
    # Noise in Qt code:
    "-bugprone-easily-swappable-parameters",
    "-bugprone-implicit-widening-of-multiplication-result",
    "-bugprone-narrowing-conversions",
    "-bugprone-signed-bitwise",  # Qt's flags; new in clang-tidy 23
    "-bugprone-suspicious-include",  # the moc includes
    "-clang-analyzer-optin.core.EnumCastOutOfRange",  # QFlags, QSizePolicy
    "-performance-enum-size",
    "-performance-use-std-move",  # new in clang-tidy 23, small gains only
    "-performance-implicit-conversion-in-loop",  # for (const QJsonValue &value : array)
]
# Tests may crash on an empty optional: that is a failed test.
TIDY_CHECKS_OFF_IN_TESTS = [
    "-bugprone-unchecked-optional-access",
    "-bugprone-assignment-in-if-condition",
    "-clang-analyzer-security.FloatLoopCounter",
]

# Flags of a GCC build that Clang refuses or complains about (the first one comes with Arch's Qt).
GCC_ONLY_FLAGS = re.compile(r" (-mno-direct-extern-access|-Wlogical-op)(?= |$)")

# How many files that include a changed header are analyzed besides its own .cpp file.
MAX_OTHER_USERS = 3

DIAGNOSTIC = re.compile(r"^(?P<file>/[^:]+):(?P<line>\d+):(?P<column>\d+): (?P<kind>warning|error|fatal error): (?P<text>.*?)(?: \[(?P<check>[^\]]+)\])?$")
# The source excerpt below a diagnostic: "  163 |         quint64 lastUse;"
EXCERPT = re.compile(r"^\s*(\d+) \| ")


class AnalysisError(Exception):
    pass


def git(*arguments):
    result = subprocess.run(["git", *arguments], cwd=ROOT, capture_output=True, text=True)
    if result.returncode:
        raise AnalysisError(f"git {' '.join(arguments)}: {result.stderr.strip()}")
    return result.stdout


def is_own_code(path):
    return path.startswith(OWN_CODE) and not path.startswith(NOT_BUILT_HERE) and path.endswith((".cpp", ".h"))


def changed_files(arguments):
    """The changed files of our code and the revision their lines are compared with."""
    revision = "HEAD"
    options = []
    if arguments.staged:
        options = ["--cached"]
    elif arguments.base:
        revision = git("merge-base", arguments.base, "HEAD").strip()
    files = git("diff", *options, "--name-only", "--diff-filter=d", "-z", revision, "--", *OWN_CODE).split("\0")
    if not arguments.staged:
        files += git("ls-files", "--others", "--exclude-standard", "-z", "--", *OWN_CODE).split("\0")
    return sorted({path for path in files if is_own_code(path)}), revision


def changed_lines(path, revision):
    """The changed lines of the file as it is on disk (that is what gets analyzed), None for all."""
    if not git("ls-tree", "--name-only", revision, "--", path).strip():
        return None
    lines = set()
    for match in re.finditer(r"^@@ -\S+ \+(\d+)(?:,(\d+))? @@", git("diff", "--no-ext-diff", "-U0", revision, "--", path), re.MULTILINE):
        start, count = int(match[1]), int(match[2] or 1)
        lines.update(range(start, start + count))
    return lines


def compiled_files(build_dir, copy_dir):
    """The files of this build; writes its compile commands without GCC's own flags to copy_dir."""
    database = build_dir / "compile_commands.json"
    if not database.is_file():
        raise AnalysisError(f"{database} is missing: configure and build first, or name another directory with --build-dir")
    entries = json.loads(database.read_text())
    files = set()
    for entry in entries:
        entry["command"] = GCC_ONLY_FLAGS.sub("", entry["command"])
        path = Path(os.path.realpath(os.path.join(entry["directory"], entry["file"])))
        if path.is_relative_to(ROOT):
            files.add(str(path.relative_to(ROOT)))
    (copy_dir / "compile_commands.json").write_text(json.dumps(entries))
    return files


def included_names(path):
    text = (ROOT / path).read_text(errors="replace")
    return {Path(name).name for name in re.findall(r'^\s*#\s*include\s*[<"]([^">]+)[">]', text, re.MULTILINE)}


def translation_units(files, compiled):
    """
    The .cpp files to analyze for the changed files. A header is seen through its own one and a few
    others that include it: some checks only report what the including file uses.
    """
    units, missing, sources = set(), [], {}
    for path in files:
        if path.endswith(".cpp"):
            if path in compiled:
                units.add(path)
            else:
                missing.append(path)
            continue
        if not sources:
            sources = {path: included_names(path) for path in sorted(compiled | set(git("ls-files", "--", "src/**.h").splitlines()))}
        own = path[:-2] + ".cpp"
        # The files that include it, or else those that do so through another header.
        users, headers, seen = [], {path}, set()
        while headers and not users:
            seen |= headers
            names = {Path(header).name for header in headers}
            including = [file for file, included in sources.items() if file != own and file not in seen and included & names]
            users = [file for file in including if file.endswith(".cpp")]
            headers = {file for file in including if file.endswith(".h")}
        users.sort(key=lambda unit: "/tests/" in unit)  # tests last
        found = ([own] if own in compiled else []) + users[:MAX_OTHER_USERS]
        units.update(found)
        if not found:
            missing.append(path)
    return sorted(units), missing


def analyze(tool, unit, database_dir):
    if tool == "clazy":
        command = ["clazy-standalone", "-p", str(database_dir), f"--checks={CLAZY_CHECKS}", f"--header-filter={HEADER_FILTER}"]
    else:
        checks = TIDY_CHECKS + (TIDY_CHECKS_OFF_IN_TESTS if "/tests/" in unit else [])
        command = ["clang-tidy", "-p", str(database_dir), "--quiet", f"--checks={','.join(checks)}", f"--header-filter={HEADER_FILTER}"]
    result = subprocess.run(["nice", "-n", "10", *command, str(ROOT / unit)], cwd=ROOT, capture_output=True, text=True, errors="replace")
    findings, problems = {}, []
    excerpt = None
    for line in (result.stdout + "\n" + result.stderr).splitlines():
        match = DIAGNOSTIC.match(line)
        if not match:
            # Some checks report the struct and show the member meant only in the excerpt.
            shown = EXCERPT.match(line)
            if shown and excerpt is not None:
                excerpt.add(int(shown[1]))
            elif ": note: " in line:
                excerpt = None
            elif line.startswith("error: "):  # about the command, not a place in the code
                problems.append(f"{tool} on {unit}: {line}")
            continue
        excerpt = None
        check = match["check"] or ""
        if match["kind"] != "warning":
            problems.append(line)
            continue
        if check.startswith("clang-diagnostic-") or (tool == "clazy" and not check.startswith("-Wclazy-")):
            continue  # compiler warnings: the build shows them
        path = Path(os.path.realpath(match["file"]))
        if path.is_relative_to(ROOT) and is_own_code(str(path.relative_to(ROOT))):
            excerpt = {int(match["line"])}
            findings[(str(path.relative_to(ROOT)), int(match["line"]), int(match["column"]), check)] = (match["text"], excerpt)
    if result.returncode and not problems:
        problems.append(f"{tool} failed on {unit} (exit code {result.returncode}): {result.stderr.strip()[-500:]}")
    return findings, problems


def install_hook():
    hooks = Path(git("rev-parse", "--path-format=absolute", "--git-path", "hooks").strip())
    if not (hooks / "pre-commit").is_file():
        raise AnalysisError(f"{hooks}/pre-commit is missing: run cmake once, KDE's hook then runs the ones in pre-commit.d")
    # KDE's hook runs ./"$HOOK": wrong in a linked worktree, where git calls it with an absolute path.
    # CMake may write the hook again; the main checkout works either way.
    main_hook = hooks / "pre-commit"
    main_hook.write_text(main_hook.read_text().replace('        ./"$PRE_COMMIT_D_HOOK"\n', '        "$PRE_COMMIT_D_HOOK"\n'))
    hook = hooks / "pre-commit.d" / "static-analysis"
    hook.parent.mkdir(exist_ok=True)
    hook.write_text(
        "#!/bin/sh\n"
        "# Installed by ci/static-analysis.py --install-hook\n"
        'script="$(git rev-parse --show-toplevel)/ci/static-analysis.py"\n'
        '[ -f "$script" ] || exit 0 # a branch without it\n'
        'exec python3 "$script" --staged\n'
    )
    hook.chmod(0o755)
    print(f"Installed {hook}")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    what = parser.add_mutually_exclusive_group()
    what.add_argument("--staged", action="store_true", help="the files about to be committed")
    what.add_argument("--base", metavar="REVISION", help="everything changed since the revision")
    what.add_argument("--all", action="store_true", help="all files, all lines")
    what.add_argument("--install-hook", action="store_true", help="install the pre-commit hook in this clone")
    parser.add_argument("--build-dir", type=Path, default=ROOT.parent / "build-whale")
    parser.add_argument("--tool", choices=("clazy", "clang-tidy"), help="only this one")
    parser.add_argument("--skip-unbuilt", action="store_true", help="only mention files the build leaves out (CI: no dev automation)")
    parser.add_argument("--jobs", type=int, default=max(1, (os.cpu_count() or 2) - 2))
    arguments = parser.parse_args()

    if arguments.install_hook:
        install_hook()
        return 0

    if arguments.all:
        files = [path for path in git("ls-files", "--", *OWN_CODE).splitlines() if is_own_code(path)]
        lines = {}
    else:
        files, revision = changed_files(arguments)
        lines = {path: changed_lines(path, revision) for path in files}
    if not files:
        return 0

    tools = [arguments.tool] if arguments.tool else ["clazy", "clang-tidy"]
    for tool in tools:
        program = "clazy-standalone" if tool == "clazy" else tool
        if not shutil.which(program):
            raise AnalysisError(f"{program} is not installed")
    build_dir = arguments.build_dir.resolve()
    with tempfile.TemporaryDirectory(prefix="orcinus-analysis-") as directory:
        return run(arguments, tools, files, lines, build_dir, Path(directory))


def run(arguments, tools, files, lines, build_dir, database_dir):
    compiled = compiled_files(build_dir, database_dir)
    if arguments.all:
        # Headers are seen through the files that include them; what this build leaves out is no error here.
        units, missing = sorted(path for path in files if path in compiled), []
    else:
        units, missing = translation_units(files, compiled)

    findings, problems = {}, []
    for path in missing:
        if arguments.skip_unbuilt:
            print(f"Skipped, not part of this build: {path}", file=sys.stderr)
        else:
            problems.append(f"{path} is not part of the build in {build_dir}: build first")
    print(f"Static analysis: {len(files)} files, {len(units)} to analyze", file=sys.stderr)
    with concurrent.futures.ThreadPoolExecutor(arguments.jobs) as pool:
        for found, failed in pool.map(lambda job: analyze(*job, database_dir), [(tool, unit) for tool in tools for unit in units]):
            findings.update(found)
            problems += failed

    shown = 0
    for (path, line, column, check), (text, excerpt) in sorted(findings.items(), key=lambda finding: finding[0]):
        if arguments.all or (path in lines and (lines[path] is None or excerpt & lines[path])):
            print(f"{path}:{line}:{column}: {text} [{check.removeprefix('-W')}]")
            shown += 1
    for problem in dict.fromkeys(problems):
        print(f"error: {problem}", file=sys.stderr)
    if problems:
        return 2
    if shown:
        print(f"{shown} findings. Fix them, or silence a false alarm in place (see ci/static-analysis.py --help).", file=sys.stderr)
    return 1 if shown else 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except AnalysisError as error:
        print(f"Static analysis not done: {error}", file=sys.stderr)
        sys.exit(2)
