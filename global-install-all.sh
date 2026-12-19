#!/usr/bin/env bash

# SPDX-FileCopyrightText: 2026 Orcinus contributors
# SPDX-License-Identifier: GPL-2.0-or-later

# Installs Orcinus and its Git plugin (../orcinus-git) system-wide under /usr in one step, so their
# plugin API versions always fit together.
#
# A developer helper for the maintainer's setup, like the two scripts it builds on:
# global-install-orcinus.sh and ../orcinus-git/global-install-orcinus-git.sh. It asks for the
# password once, in the dialog of the desktop (pkexec), so it also works without a terminal.
#
# Steps:
# 1. As the user: build both, stage them into a temporary folder, run all checks of the two
#    scripts. If the plugin SDK in ../install-whale has another API version, it is updated from
#    ../build-whale first.
# 2. Close the running windows of the installed Orcinus (not of a development build), as if the user
#    had closed them: tabs are saved, a running copy job is finished first. If Orcinus asks
#    something and is not closed within a minute, nothing is installed. It is never killed.
# 3. As root: unpack the checked files below / and refresh the desktop and icon caches. Nothing is
#    built as root, and nothing is installed if a check of either part fails.
# 4. As the user: compare the installed files with the staged ones.
#
# Options:
#   --check       Only step 1.
#   --no-plugin   Only Orcinus. Fails if the installed plugin would no longer be loaded.
#   --keep-open   Do not close Orcinus; it uses the new version after a restart.
#   --root DIR    Install below DIR instead of /, without pkexec (to test this script).

set -euo pipefail

script_path="$(readlink -f -- "${BASH_SOURCE[0]}")"
script_dir="$(dirname -- "${script_path}")"
prefix=/usr
arch_libdir=lib/x86_64-linux-gnu

# ---- step 3, as root ----
# Arguments: the archive, its SHA-256, the folder to install to.
root_step() {
    local archive="$1" checksum="$2" target="$3" work
    umask 022
    # A copy of our own: the file the user can write to may change after the check.
    work="$(mktemp -d)"
    trap "rm -rf -- '${work}'" EXIT
    cp -- "${archive}" "${work}/files.tar"
    if [[ "$(sha256sum < "${work}/files.tar" | cut -d' ' -f1)" != "${checksum}" ]]; then
        echo "Error: the archive has changed." >&2
        exit 1
    fi
    # Only files and links below usr/. No folders: those that exist must keep their permissions.
    if tar -tvf "${work}/files.tar" | grep -qv '^[-lh]' \
        || tar -tf "${work}/files.tar" | grep -qvE '^usr/' \
        || tar -tf "${work}/files.tar" | grep -qE '(^|/)\.\.(/|$)'; then
        echo "Error: unexpected entries in the archive." >&2
        exit 1
    fi
    # Existing files are replaced by new ones, not overwritten: a running Orcinus keeps its own.
    tar -xpf "${work}/files.tar" -C "${target}" --unlink-first --no-same-owner
    update-desktop-database "${target%/}${prefix}/share/applications" || true
    gtk-update-icon-cache -q "${target%/}${prefix}/share/icons/hicolor" || true
}

if [[ "${1:-}" == --root-step ]]; then
    [[ $# -eq 4 ]] || exit 2
    root_step "$2" "$3" "$4"
    exit 0
fi

# ---- the other steps, as the user ----
check_only=0
with_plugin=1
keep_open=0
close_timeout="${ORCINUS_CLOSE_TIMEOUT:-60}" # seconds
target=/
while [[ $# -gt 0 ]]; do
    case "$1" in
    --check) check_only=1 ;;
    --no-plugin) with_plugin=0 ;;
    --keep-open) keep_open=1 ;;
    --root)
        [[ -d "${2:-}" ]] || { echo "Error: --root needs an existing folder." >&2; exit 2; }
        target="$(cd -- "$2" && pwd -P)"
        shift
        ;;
    *)
        echo "Usage: $0 [--check] [--no-plugin] [--keep-open] [--root DIR]" >&2
        exit 2
        ;;
    esac
    shift
done

if [[ ${EUID} -eq 0 ]]; then
    echo "Error: run this as your user; it asks for the password itself." >&2
    exit 1
fi

parent_dir="$(dirname -- "${script_dir}")"
plugin_script="${parent_dir}/orcinus-git/global-install-orcinus-git.sh"
if [[ ${with_plugin} -eq 1 && ! -f "${plugin_script}" ]]; then
    echo "Error: ${plugin_script} is missing (--no-plugin installs only Orcinus)." >&2
    exit 1
fi

work_dir="$(mktemp -d)"
trap 'rm -rf -- "${work_dir}"' EXIT
mkdir "${work_dir}/orcinus" "${work_dir}/plugin" "${work_dir}/all"

# The plugin API version of the Orcinus below $1, e.g. "0.3"; empty if there is none.
api_version() {
    local library
    library="$(readlink -f -- "$1${prefix}/${arch_libdir}/orcinus/liborcinusplugins.so.0")" || return 0
    sed -n 's/^.*liborcinusplugins\.so\.\([0-9]*\.[0-9]*\).*$/\1/p' <<< "${library}"
}

# The plugin API version of the SDK in ../install-whale; empty if there is none.
sdk_version() {
    local file="${parent_dir}/install-whale/${arch_libdir}/cmake/OrcinusPlugins/OrcinusPluginsConfigVersion.cmake"
    [[ ! -f "${file}" ]] || sed -n 's/^set(PACKAGE_VERSION "\([0-9.]*\)")$/\1/p' "${file}" | head -n 1
}

# The process IDs of the Orcinus installed below the target, also if its file was replaced since.
running_orcinus() {
    local pid exe
    for pid in $(pgrep -u "${EUID}" -x orcinus || true); do
        exe="$(readlink -- "/proc/${pid}/exe" || true)"
        if [[ "${exe% (deleted)}" == "${target%/}${prefix}/bin/orcinus" ]]; then
            echo "${pid}"
        fi
    done
}

close_orcinus() {
    local pids pid second
    pids="$(running_orcinus)"
    [[ -n "${pids}" ]] || return 0
    echo "==> Closing Orcinus ($(wc -w <<< "${pids}") running)"
    for pid in ${pids}; do
        # Does not wait for the answer: the window may ask the user something first.
        busctl --user call --expect-reply=false "io.github.arkarit.orcinus-${pid}" /MainApplication \
            org.qtproject.Qt.QApplication closeAllWindows || true
    done
    for ((second = 0; second < close_timeout; ++second)); do
        [[ -n "$(running_orcinus)" ]] || return 0
        if [[ ${second} -eq 3 ]]; then
            echo "    Waiting: Orcinus asks something, or it finishes a job."
        fi
        sleep 1
    done
    echo "Error: Orcinus is still running (process $(running_orcinus | xargs)). Nothing was installed." >&2
    echo "       Close it and start this script again, or use --keep-open." >&2
    return 1
}

echo "##### Orcinus"
"${script_dir}/global-install-orcinus.sh" --stage "${work_dir}/orcinus"
api="$(api_version "${work_dir}/orcinus")"
if [[ -z "${api}" ]]; then
    echo "Error: the plugin API version of the new Orcinus is unknown." >&2
    exit 1
fi

if [[ ${with_plugin} -eq 1 ]]; then
    echo "##### Git plugin"
    if [[ -z "${ORCINUS_SDK_PREFIX:-}" && "$(sdk_version)" != "${api}" ]]; then
        echo "==> Updating the plugin SDK in ${parent_dir}/install-whale to API ${api}"
        cmake --build "${parent_dir}/build-whale"
        cmake --install "${parent_dir}/build-whale" > /dev/null
    fi
    "${plugin_script}" --stage "${work_dir}/plugin" "${work_dir}/orcinus"
elif [[ -e "${target%/}${prefix}/${arch_libdir}/qt6/plugins/orcinus/plugins/orcinus_git.so" && "$(api_version "${target%/}")" != "${api}" ]]; then
    echo "Error: the installed Git plugin needs plugin API $(api_version "${target%/}"), the new Orcinus has ${api}." >&2
    echo "       Install both (without --no-plugin)." >&2
    exit 1
fi

# Both in one archive. Files and links only, see root_step().
for part in orcinus plugin; do
    (cd "${work_dir}/${part}" && find . ! -type d -printf '%P\n' | LC_ALL=C sort) > "${work_dir}/${part}.list"
done
if [[ -n "$(LC_ALL=C comm -12 "${work_dir}/orcinus.list" "${work_dir}/plugin.list")" ]]; then
    echo "Error: Orcinus and the plugin contain the same files." >&2
    exit 1
fi
cp -a "${work_dir}/orcinus/." "${work_dir}/plugin/." "${work_dir}/all/"
cat "${work_dir}/orcinus.list" "${work_dir}/plugin.list" > "${work_dir}/all.list"
tar -C "${work_dir}/all" --no-recursion --owner=0 --group=0 -cf "${work_dir}/files.tar" -T "${work_dir}/all.list"
checksum="$(sha256sum < "${work_dir}/files.tar" | cut -d' ' -f1)"

echo "##### Ready: $(wc -l < "${work_dir}/all.list") files, plugin API ${api}"
if [[ ${check_only} -eq 1 ]]; then
    echo "==> Only checked, nothing was installed."
    exit 0
fi

if [[ ${keep_open} -eq 0 ]]; then
    close_orcinus
fi

if [[ "${target}" == / ]]; then
    echo "==> Installing to ${prefix} (a dialog asks for the password)"
    pkexec /bin/bash "${script_path}" --root-step "${work_dir}/files.tar" "${checksum}" / || {
        echo "Error: not installed (cancelled, or see above)." >&2
        exit 1
    }
else
    echo "==> Installing below ${target}"
    /bin/bash "${script_path}" --root-step "${work_dir}/files.tar" "${checksum}" "${target}"
fi

echo "==> Comparing the installed files"
different=0
while IFS= read -r file; do
    if [[ -L "${work_dir}/all/${file}" ]]; then
        [[ "$(readlink -- "${work_dir}/all/${file}")" == "$(readlink -- "${target%/}/${file}")" ]] && continue
    elif cmp -s -- "${work_dir}/all/${file}" "${target%/}/${file}"; then
        continue
    fi
    echo "Different: ${target%/}/${file}" >&2
    different=1
done < "${work_dir}/all.list"
if [[ ${different} -ne 0 ]]; then
    echo "Error: the installation is not complete." >&2
    exit 1
fi

if [[ "${target}" == / ]]; then
    # For the uninstall and the next collision check.
    sed 's|^|/|' "${work_dir}/orcinus.list" > "${parent_dir}/build-whale-system/install_manifest.txt"
    if [[ ${with_plugin} -eq 1 ]]; then
        sed 's|^|/|' "${work_dir}/plugin.list" > "${parent_dir}/build-orcinus-git-system/install_manifest.txt"
    fi
    kbuildsycoca6 > /dev/null 2>&1 || true
    if [[ -n "$(running_orcinus)" ]]; then
        echo "Note: Orcinus is running. Restart it to use the new version." >&2
    fi
fi
echo "==> Done."
