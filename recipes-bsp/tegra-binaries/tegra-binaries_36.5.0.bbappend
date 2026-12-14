FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

# FORECR_CARRIER_BOARD_TYPE is set in local.conf (its default is defined in
# linux-jammy-nvidia-tegra_5.15.bbappend).
#
# FORECR_PINMUX_POST_CONFIG selects the pinmux files of an older board
# revision, e.g. "-BEFORE-REV12" for DSBOARD-AGXMAX. The matching directory
# must exist under files/.
FORECR_PINMUX_POST_CONFIG ??= ""

# Directory under files/ with the bootloader files of the selected board.
FORECR_BOOTLOADER_DIR = "${FORECR_CARRIER_BOARD_TYPE}${FORECR_PINMUX_POST_CONFIG}"

# Only the files of the selected board are fetched.
SRC_URI:append = " file://${FORECR_BOOTLOADER_DIR}/bootloader/"

do_preconfigure:append() {
    cp -rf ${WORKDIR}/${FORECR_BOOTLOADER_DIR}/bootloader/* ${S}/bootloader/
}
