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
#   <BOARD>   looked up from FORECR_CARRIER_BOARD_TYPE (table below)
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
# custom value (see the FORECR_ODMDATA table below). Boards without an entry
# keep the machine default from meta-tegra. To override it manually use
#   ODMDATA:forcevariable = "..."
#
# Set FORECR_DTB_SUPER = "1" to select the "-nv-super" variant of the Orin NX /
# Orin Nano device trees (Super power modes).

FORECR_DTB_SUPER ??= "0"

# Machine names that are aliases and do not follow the pXXXX-YYYY-pZZZZ-WWWW
# naming scheme.
FORECR_DTB_MODULE_ALIAS[jetson-agx-orin-devkit]            = "p3737-0000+p3701-0000"
FORECR_DTB_MODULE_ALIAS[jetson-agx-orin-devkit-industrial] = "p3737-0000+p3701-0008"

# FORECR_CARRIER_BOARD_TYPE -> board part of the DTB name.
FORECR_DTB_BOARD[DSBOARD-AGX]     = "dsboard-agx-base"
FORECR_DTB_BOARD[DSBOARD-AGXMAX]  = "dsboard-agxmax-base"
FORECR_DTB_BOARD[DSBOARD-AGXS]    = "dsboard-agxs-base"
FORECR_DTB_BOARD[DSBOARD-NX2]     = "dsboard-nx2"
FORECR_DTB_BOARD[DSBOARD-ORNX]    = "dsboard-ornx"
FORECR_DTB_BOARD[DSBOARD-ORNX-LAN] = "dsboard-ornx-lan-base"
FORECR_DTB_BOARD[DSBOARD-ORNXS]   = "dsboard-ornxs-base"
FORECR_DTB_BOARD[MILBOARD-AGX]    = "milboard-agx-base"
FORECR_DTB_BOARD[MILBOARD-AGXMAX] = "milboard-agxmax-base"
FORECR_DTB_BOARD[MILBOARD-ORNX]   = "milboard-ornx-base"
FORECR_DTB_BOARD[RAIBOARD-AGX]    = "raiboard-agx-base"
FORECR_DTB_BOARD[RAIBOARD-ORNX]   = "raiboard-ornx-base"

FORECR_DTB_MODULE = "${@d.getVarFlag('FORECR_DTB_MODULE_ALIAS', d.getVar('MACHINE')) or d.getVar('MACHINE').replace('-p', '+p')}"

FORECR_DTB_BOARD_PART = "${@d.getVarFlag('FORECR_DTB_BOARD', d.getVar('FORECR_CARRIER_BOARD_TYPE')) or bb.fatal('FORECR_CARRIER_BOARD_TYPE \"%s\" is not known to conf/forecr-config.inc. Valid values: %s' % (d.getVar('FORECR_CARRIER_BOARD_TYPE'), ', '.join(sorted(d.getVarFlags('FORECR_DTB_BOARD')))))}"

KERNEL_DEVICETREE ?= "tegra234-${FORECR_DTB_MODULE}-nv${@'-super' if d.getVar('FORECR_DTB_SUPER') == '1' else ''}-${FORECR_DTB_BOARD_PART}.dtb"

# ODMDATA for the boards that need a custom value. Boards that are not listed
# here (DSBOARD-AGXMAX, DSBOARD-AGXS, DSBOARD-NX2, RAIBOARD-AGX) use the
# ODMDATA default of the selected MACHINE.
#
# The value is applied through a per-board override so that boards without an
# entry are left untouched.
MACHINEOVERRIDES:append = ":forecr-board-${@d.getVar('FORECR_CARRIER_BOARD_TYPE').lower()}"

ODMDATA:forecr-board-dsboard-agx      = "gbe-uphy-config-0,hsstp-lane-map-3,hsio-uphy-config-0,nvhs-uphy-config-0"
ODMDATA:forecr-board-dsboard-ornx     = "gbe-uphy-config-9,hsstp-lane-map-3,hsio-uphy-config-0"
ODMDATA:forecr-board-dsboard-ornx-lan = "gbe-uphy-config-9,hsstp-lane-map-3,hsio-uphy-config-0"
ODMDATA:forecr-board-dsboard-ornxs    = "gbe-uphy-config-9,hsstp-lane-map-3,hsio-uphy-config-0"
ODMDATA:forecr-board-milboard-agx     = "gbe-uphy-config-0,hsstp-lane-map-3,hsio-uphy-config-16,nvhs-uphy-config-0"
ODMDATA:forecr-board-milboard-agxmax  = "gbe-uphy-config-22,hsstp-lane-map-3,nvhs-uphy-config-0,hsio-uphy-config-16,gbe0-enable-10g"
ODMDATA:forecr-board-milboard-ornx    = "gbe-uphy-config-9,hsstp-lane-map-3,hsio-uphy-config-0"
ODMDATA:forecr-board-raiboard-ornx    = "gbe-uphy-config-9,hsstp-lane-map-3,hsio-uphy-config-0"
