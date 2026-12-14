# Automatic KERNEL_DEVICETREE and ODMDATA selection for FORECR carrier boards.
#
# Usage (in local.conf, after MACHINE and FORECR_CARRIER_BOARD_TYPE are set):
#
#   require conf/forecr-config.inc
#
# The device tree is built from the two settings you already have to make:
#
#   KERNEL_DEVICETREE = "tegra234-<MODULE>-nv[-super]-<BOARD>.dtb"
#
#   <MODULE>  derived from MACHINE, e.g. "p3737-0000-p3701-0004"
#             -> "p3737-0000+p3701-0004"
#   <BOARD>   looked up from FORECR_CARRIER_BOARD_TYPE (conf/forecr-boards.inc)
#
# Examples:
#   MACHINE = "p3737-0000-p3701-0004", FORECR_CARRIER_BOARD_TYPE = "DSBOARD-AGX"
#     -> tegra234-p3737-0000+p3701-0004-nv-dsboard-agx-base.dtb
#   MACHINE = "p3737-0000-p3701-0005", FORECR_CARRIER_BOARD_TYPE = "DSBOARD-AGXMAX"
#     -> tegra234-p3737-0000+p3701-0005-nv-dsboard-agxmax-base.dtb
#
# KERNEL_DEVICETREE is set with "?=", so a KERNEL_DEVICETREE assignment made
# after the require line in local.conf still wins.
#
# ODMDATA is set per FORECR_CARRIER_BOARD_TYPE for the boards that need a
# custom value (see conf/forecr-boards.inc).
# Boards without an entry keep the machine default from meta-tegra. To override
# it manually use
#   ODMDATA:forcevariable = "..."
#
# Parsing stops with an explanatory error if FORECR_CARRIER_BOARD_TYPE is unset
# or unknown, if the carrier board does not support the module family of MACHINE
# (e.g. an Orin NX board with an AGX Orin machine), if FORECR_DTB_SUPER = "1" is
# used with an AGX Orin machine, or if MACHINE does not look like
# pXXXX-XXXX-pXXXX-XXXX (or a known alias). In the last case set
# KERNEL_DEVICETREE manually.
#
# How it works: the data (device tree name, module family, kernel defconfig and
# ODMDATA per board) is in conf/forecr-boards.inc, one block per board. The
# logic that combines it with MACHINE and reports errors is in
# lib/forecr/config.py (loaded through "addpylib" in layer.conf). To support a
# new carrier board only conf/forecr-boards.inc needs a new block.
#
# Set FORECR_DTB_SUPER = "1" to select the "-nv-super" variant of the Orin NX /
# Orin Nano device trees (Super power modes).

FORECR_DTB_SUPER ??= "0"

# The device tree name is built by forecr.config.device_tree() in
# lib/forecr/config.py from the board data in conf/forecr-boards.inc, MACHINE
# and FORECR_DTB_SUPER.
KERNEL_DEVICETREE ?= "${@forecr.config.device_tree(d)}"

# ODMDATA of a board is defined next to the other board data in
# conf/forecr-boards.inc as ODMDATA:forecr-board-<board> = "...". It is applied
# through a per-board override, so boards without an entry (DSBOARD-AGXMAX,
# DSBOARD-AGXS, DSBOARD-NX2, RAIBOARD-AGX) keep the ODMDATA default of the
# selected MACHINE.
MACHINEOVERRIDES:append = ":${@forecr.config.board_override(d)}"
