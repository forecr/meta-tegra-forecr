#!/usr/bin/env bash
#
# build_bitbake.sh -- set up and run a Yocto build for a forecr carrier board.
#
# Usage:
#   ./build_bitbake.sh [-y] [-n] [-b build-dir] [-h] <BOARD> <MACHINE> [bitbake-target]
#
# Examples:
#   ./build_bitbake.sh DSBOARD-AGX p3737-0000-p3701-0004
#   ./build_bitbake.sh -y MILBOARD-ORNX p3768-0000-p3767-0000 core-image-base
#
# BOARD is the FORECR_CARRIER_BOARD_TYPE (see conf/forecr-boards.inc) and
# MACHINE is the Jetson module (see "III. Choosing the MACHINE and the carrier
# board" in README.md).
#
# What it does:
#   1. Checks (and optionally installs) the host build dependencies.
#   2. Clones poky and meta-tegra next to this layer if they are missing, at
#      the versions this layer is tested with.
#   3. Creates a build directory for the BOARD / MACHINE pair from the "test"
#      template of this layer and writes BOARD and MACHINE into its local.conf.
#   4. Parses the configuration and prints the selected KERNEL_DEVICETREE,
#      ODMDATA and kernel defconfig, so a wrong combination fails in seconds
#      and not after hours of building.
#   5. Runs bitbake for the target (default: core-image-base).
#
# Expected directory layout (this script lives in meta-tegra-forecr):
#   <dir>/poky  <dir>/meta-tegra  <dir>/meta-tegra-forecr  <dir>/build-*
#
# Environment variables:
#   POKY_URI, POKY_BRANCH, POKY_REV              poky to clone / expect
#   META_TEGRA_URI, META_TEGRA_BRANCH, META_TEGRA_REV   meta-tegra to clone / expect
#   An empty *_REV uses the head of the branch instead of the tested commit.
#   The revisions are only checked out for a fresh clone. An existing clone is
#   never changed; a warning is printed if it is at another revision.

set -euo pipefail

THIS_SCRIPT=$(readlink -f "${BASH_SOURCE[0]}")
LAYER_DIR=$(dirname "${THIS_SCRIPT}")
YOCTO_DIR=$(dirname "${LAYER_DIR}")

# Versions this layer is tested with (L4T R36.5.0 / JetPack 6.2.2).
# Keep them in sync with "I. Dependencies and tested versions" in README.md.
POKY_URI="${POKY_URI:-https://git.yoctoproject.org/poky}"
POKY_BRANCH="${POKY_BRANCH:-scarthgap}"
POKY_REV="${POKY_REV-9916b7471e}"
POKY_DIR="${YOCTO_DIR}/poky"

META_TEGRA_URI="${META_TEGRA_URI:-https://github.com/OE4T/meta-tegra.git}"
META_TEGRA_BRANCH="${META_TEGRA_BRANCH:-scarthgap}"
META_TEGRA_REV="${META_TEGRA_REV-a54b81a1}"
META_TEGRA_DIR="${YOCTO_DIR}/meta-tegra"

TEMPLATE_DIR="${LAYER_DIR}/conf/templates/test"
BOARDS_FILE="${LAYER_DIR}/conf/forecr-boards.inc"

# Host packages for the build and for flashing (Ubuntu / Debian).
REQUIRED_PACKAGES=(
    gawk wget git diffstat unzip texinfo gcc build-essential chrpath
    socat cpio python3 python3-pip python3-pexpect xz-utils debianutils
    iputils-ping python3-git python3-jinja2 python3-subunit zstd liblz4-tool
    file locales libacl1
    bmap-tools cpp device-tree-compiler gdisk libxml2-utils tar udisks2 usbutils
)

# Machines of the README matrix. Other machines are accepted with a warning.
KNOWN_MACHINES=(
    p3737-0000-p3701-0004 p3737-0000-p3701-0005
    jetson-agx-orin-devkit jetson-agx-orin-devkit-industrial
    p3768-0000-p3767-0000 p3768-0000-p3767-0001
    p3768-0000-p3767-0003 p3768-0000-p3767-0004
)

ASSUME_YES=0
SETUP_ONLY=0
BUILD_DIR=""

# Boards of the layer, read from conf/forecr-boards.inc.
get_boards() {
    sed -n 's/^FORECR_BOARD_SOM\[\([^]]*\)\].*/\1/p' "${BOARDS_FILE}"
}

# Module family a board is designed for (p3701 or p3767).
board_family() {
    sed -n "s/^FORECR_BOARD_SOM\\[$1\\] *= *\"\\(.*\\)\"/\\1/p" "${BOARDS_FILE}"
}

# Module family of a MACHINE, empty if it cannot be told from the name.
machine_family() {
    case "$1" in
        *p3701*|jetson-agx-orin-*) echo p3701 ;;
        *p3767*|jetson-orin-*)     echo p3767 ;;
    esac
}

usage() {
    cat <<EOF
Usage: $(basename "$0") [-y] [-n] [-b build-dir] [-h] <BOARD> <MACHINE> [bitbake-target]

  -y   install missing host packages without asking
  -n   set up and check the build directory only, do not run bitbake
  -b   build directory (default: <dir>/build-<board>-<machine>)
  -h   show this help

BOARD (FORECR_CARRIER_BOARD_TYPE):
$(get_boards | sed 's/^/  - /')

MACHINE (Jetson module):
$(printf '  - %s\n' "${KNOWN_MACHINES[@]}")

Example:
  $(basename "$0") DSBOARD-AGX p3737-0000-p3701-0004
EOF
    exit "${1:-1}"
}

die() {
    echo "error: $*" >&2
    exit 1
}

while getopts "b:ynh" opt; do
    case "${opt}" in
        b) BUILD_DIR=$(readlink -m "${OPTARG}") ;;
        y) ASSUME_YES=1 ;;
        n) SETUP_ONLY=1 ;;
        h) usage 0 ;;
        *) usage 1 ;;
    esac
done
shift $((OPTIND - 1))

[ $# -ge 2 ] || usage
BOARD="$1"
MACHINE="$2"
TARGET="${3:-core-image-base}"

# BitBake refuses to run as root.
[ "$(id -u)" -ne 0 ] || die "do not run this script as root, BitBake refuses to build as root."

# --- 0. check BOARD and MACHINE before anything is downloaded ----------------
[ -f "${BOARDS_FILE}" ] || die "${BOARDS_FILE} not found. Run this script from a meta-tegra-forecr checkout."
[ -d "${TEMPLATE_DIR}" ] || die "${TEMPLATE_DIR} not found."

family=$(board_family "${BOARD}")
if [ -z "${family}" ]; then
    die "unknown board '${BOARD}'. Valid boards: $(get_boards | tr '\n' ' ')"
fi

known=0
for m in "${KNOWN_MACHINES[@]}"; do
    [ "${MACHINE}" = "${m}" ] && known=1
done
[ "${known}" -eq 1 ] || echo "warning: '${MACHINE}' is not in the machine list of README.md (see -h), continuing anyway." >&2

mfamily=$(machine_family "${MACHINE}")
if [ -n "${mfamily}" ] && [ "${mfamily}" != "${family}" ]; then
    die "${BOARD} is designed for ${family} modules, but ${MACHINE} is a ${mfamily} module (p3701 = AGX Orin, p3767 = Orin NX/Nano)."
fi

[ -n "${BUILD_DIR}" ] || BUILD_DIR="${YOCTO_DIR}/build-$(echo "${BOARD}" | tr 'A-Z' 'a-z')-${MACHINE}"

# --- 1. host packages --------------------------------------------------------
echo "==> Checking host build dependencies..."
if ! command -v dpkg >/dev/null 2>&1; then
    echo "warning: dpkg not found, skipping the dependency check (not a Debian/Ubuntu host?)" >&2
else
    missing=()
    for pkg in "${REQUIRED_PACKAGES[@]}"; do
        dpkg -s "${pkg}" >/dev/null 2>&1 || missing+=("${pkg}")
    done

    if [ "${#missing[@]}" -gt 0 ]; then
        echo "Missing packages: ${missing[*]}"
        if [ "${ASSUME_YES}" -eq 1 ]; then
            reply=y
        else
            # Without a terminal (no stdin) the answer is "no", not an abort.
            read -rp "Install them now with sudo apt-get install? [y/N] " reply || reply=n
        fi
        if [[ "${reply}" =~ ^[Yy]$ ]]; then
            sudo apt-get update
            sudo apt-get install -y "${missing[@]}"
        else
            echo "Continuing without installing, the build may fail." >&2
        fi
    else
        echo "All required host packages are present."
    fi
fi

# BitBake refuses to start without an en_US.UTF-8 locale.
if command -v locale >/dev/null 2>&1 && ! locale -a | grep -qiE '^en_US\.utf-?8$'; then
    die "the locale en_US.UTF-8 is missing, BitBake cannot start. Run: sudo locale-gen en_US.UTF-8 && sudo update-locale"
fi

# --- 2. poky and meta-tegra --------------------------------------------------
# $1 directory, $2 URI, $3 branch, $4 revision (may be empty)
clone_if_missing() {
    local dir="$1" uri="$2" branch="$3" rev="$4"

    if [ -e "${dir}/.git" ]; then
        local head
        head=$(git -C "${dir}" rev-parse --short=10 HEAD)
        echo "==> $(basename "${dir}") exists (${head}), leaving it alone"
        if [ -n "${rev}" ] && [[ "$(git -C "${dir}" rev-parse HEAD)" != "${rev}"* ]]; then
            echo "warning: $(basename "${dir}") is not at the tested revision ${rev}." >&2
        fi
        return
    fi

    [ ! -e "${dir}" ] || die "${dir} exists but is not a git checkout."
    echo "==> Cloning ${uri} (branch ${branch}) into ${dir}"
    git clone -b "${branch}" "${uri}" "${dir}"
    if [ -n "${rev}" ]; then
        echo "==> Checking out the tested revision ${rev}"
        git -C "${dir}" checkout -q "${rev}"
    fi
}

clone_if_missing "${POKY_DIR}" "${POKY_URI}" "${POKY_BRANCH}" "${POKY_REV}"
clone_if_missing "${META_TEGRA_DIR}" "${META_TEGRA_URI}" "${META_TEGRA_BRANCH}" "${META_TEGRA_REV}"

# --- 3. build directory ------------------------------------------------------
echo "==> Build directory: ${BUILD_DIR}"
LOCAL_CONF="${BUILD_DIR}/conf/local.conf"

# oe-init-build-env has to be sourced, and it is not written for "set -u".
# It only uses TEMPLATECONF when the build directory has no conf/ yet.
set +euo pipefail
TEMPLATECONF="${TEMPLATE_DIR}" source "${POKY_DIR}/oe-init-build-env" "${BUILD_DIR}" >/dev/null
rc=$?
set -euo pipefail
[ "${rc}" -eq 0 ] || die "oe-init-build-env failed."
[ -f "${LOCAL_CONF}" ] || die "${LOCAL_CONF} was not created."

# Write BOARD and MACHINE into local.conf. The template has one active line
# for each of them; replacing it keeps the script safe to run again.
for var in MACHINE FORECR_CARRIER_BOARD_TYPE; do
    grep -q "^${var} ?= " "${LOCAL_CONF}" || \
        die "${LOCAL_CONF} has no '${var} ?= ...' line. It was not created from the template of this layer; edit it by hand or use a new build directory."
done
sed -i -e "s|^MACHINE ?= .*|MACHINE ?= \"${MACHINE}\"|" \
       -e "s|^FORECR_CARRIER_BOARD_TYPE ?= .*|FORECR_CARRIER_BOARD_TYPE ?= \"${BOARD}\"|" \
       "${LOCAL_CONF}"
echo "==> local.conf: MACHINE = ${MACHINE}, FORECR_CARRIER_BOARD_TYPE = ${BOARD}"

# A script to enter this build environment again in a new shell.
{
    echo '#!/bin/bash'
    printf 'source %q %q\n' "${POKY_DIR}/oe-init-build-env" "${BUILD_DIR}"
} > "${BUILD_DIR}/env_setup.sh"
echo "    In a new shell: source ${BUILD_DIR}/env_setup.sh"

# --- 4. check the configuration before building -----------------------------
echo "==> Checking the layers and the configuration..."
set +euo pipefail
cd "${BUILD_DIR}"
layers=$(bitbake-layers show-layers 2>&1)
rc=$?
set -euo pipefail
if [ "${rc}" -ne 0 ]; then
    echo "${layers}" >&2
    die "bitbake-layers failed."
fi
for layer in meta-tegra meta-tegra-forecr; do
    echo "${layers}" | grep -q "/${layer} " || die "layer ${layer} is not in ${BUILD_DIR}/conf/bblayers.conf."
done

# Parsing these recipes runs forecr-config.inc and the layer checks, so an
# unsupported board / machine combination stops here with its message.
# meta-tegra builds the device trees in nvidia-kernel-oot-dtb and clears
# KERNEL_DEVICETREE inside the kernel recipe, so each value is read from the
# recipe that uses it.
show_vars() {
    local recipe="$1" pattern="$2" log="${BUILD_DIR}/bitbake-e-${1//\//_}.log"
    if ! bitbake -e "${recipe}" > "${log}" 2> "${log}.err"; then
        cat "${log}.err" >&2
        die "the configuration does not parse (log: ${log}.err)."
    fi
    # Warnings of the layers, e.g. a different L4T release than the tested one.
    grep -E 'WARNING' "${log}.err" || true
    grep -E "^(${pattern})=" "${log}" || true
}
show_vars nvidia-kernel-oot-dtb 'MACHINE|FORECR_CARRIER_BOARD_TYPE|KERNEL_DEVICETREE|ODMDATA'
show_vars virtual/kernel 'KBUILD_DEFCONFIG'

if [ "${SETUP_ONLY}" -eq 1 ]; then
    echo "==> Setup finished (-n), not building. Build with:"
    echo "    source ${BUILD_DIR}/env_setup.sh && bitbake ${TARGET}"
    exit 0
fi

# --- 5. build ----------------------------------------------------------------
echo "==> Building '${TARGET}' for ${BOARD} on ${MACHINE}"
bitbake "${TARGET}"

echo "==> Build finished. The flash package is in:"
echo "    ${BUILD_DIR}/tmp/deploy/images/${MACHINE}/"
echo "See 'V. Building and flashing' in README.md to flash it."
