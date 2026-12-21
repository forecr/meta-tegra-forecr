FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

# FORECR_CARRIER_BOARD_TYPE is set in local.conf (default: "JETSON", see
# conf/forecr-boards.inc).
#
# FORECR_PINMUX_POST_CONFIG selects the pinmux files of an older board
# revision, e.g. "-BEFORE-REV12" for DSBOARD-AGXMAX. The matching directory
# must exist under files/.
FORECR_PINMUX_POST_CONFIG ??= ""

# Directory under files/ with the bootloader files of the selected board.
# Empty for a build without a FORECR board: nothing is fetched or replaced.
FORECR_BOOTLOADER_DIR = "${@forecr.config.bootloader_dir(d)}"

# Only the files of the selected board are fetched.
SRC_URI:append = "${@' file://%s/bootloader/' % d.getVar('FORECR_BOOTLOADER_DIR') if d.getVar('FORECR_BOOTLOADER_DIR') else ''}"

do_preconfigure:append() {
    if [ -n "${FORECR_BOOTLOADER_DIR}" ]; then
        cp -rf ${WORKDIR}/${FORECR_BOOTLOADER_DIR}/bootloader/* ${S}/bootloader/
    fi
}

# Layer checks, run once when the recipes are parsed:
#  - warn when the L4T release is not the one the layer is tested with,
#  - stop when FORECR_AI_FEATURES has a wrong name or needs a missing layer.
python () {
    forecr.config.check_l4t_version(d)
    forecr.config.check_ai_features(d)
}
