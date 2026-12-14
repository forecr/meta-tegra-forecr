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
# custom value (see the ODMDATA:forecr-board-* lines at the end of this file).
# Boards without an entry keep the machine default from meta-tegra. To override
# it manually use
#   ODMDATA:forcevariable = "..."
#
# Parsing stops with an explanatory error if FORECR_CARRIER_BOARD_TYPE is unset
# or unknown, if the carrier board does not support the module family of MACHINE
# (e.g. an Orin NX board with an AGX Orin machine), or if MACHINE does not look
# like pXXXX-XXXX-pXXXX-XXXX (or a known alias). In the last case set
# KERNEL_DEVICETREE manually.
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

# Module family each carrier board is designed for:
#   p3701 = Jetson AGX Orin, p3767 = Jetson Orin NX / Orin Nano
FORECR_BOARD_SOM[DSBOARD-AGX]      = "p3701"
FORECR_BOARD_SOM[DSBOARD-AGXMAX]   = "p3701"
FORECR_BOARD_SOM[DSBOARD-AGXS]     = "p3701"
FORECR_BOARD_SOM[DSBOARD-NX2]      = "p3767"
FORECR_BOARD_SOM[DSBOARD-ORNX]     = "p3767"
FORECR_BOARD_SOM[DSBOARD-ORNX-LAN] = "p3767"
FORECR_BOARD_SOM[DSBOARD-ORNXS]    = "p3767"
FORECR_BOARD_SOM[MILBOARD-AGX]     = "p3701"
FORECR_BOARD_SOM[MILBOARD-AGXMAX]  = "p3701"
FORECR_BOARD_SOM[MILBOARD-ORNX]    = "p3767"
FORECR_BOARD_SOM[RAIBOARD-AGX]     = "p3701"
FORECR_BOARD_SOM[RAIBOARD-ORNX]    = "p3767"

FORECR_DTB_MODULE = "${@d.getVarFlag('FORECR_DTB_MODULE_ALIAS', d.getVar('MACHINE')) or ((r := __import__('re').fullmatch(r'(p\d\d\d\d-\d\d\d\d)-(p\d\d\d\d-\d\d\d\d)', d.getVar('MACHINE'))) and '%s+%s' % r.groups()) or bb.fatal('conf/forecr-config.inc: cannot derive the device tree name from MACHINE \"%s\" (expected pXXXX-XXXX-pXXXX-XXXX or a known alias). Set KERNEL_DEVICETREE manually instead.' % d.getVar('MACHINE'))}"

FORECR_DTB_BOARD_PART = "${@d.getVarFlag('FORECR_DTB_BOARD', d.getVar('FORECR_CARRIER_BOARD_TYPE') or '') or bb.fatal('conf/forecr-config.inc: FORECR_CARRIER_BOARD_TYPE %s. Valid values: %s' % (('\"%s\" is not known' % d.getVar('FORECR_CARRIER_BOARD_TYPE')) if d.getVar('FORECR_CARRIER_BOARD_TYPE') else 'is not set', ', '.join(sorted(d.getVarFlags('FORECR_DTB_BOARD')))))}"

# Expands to an empty string; stops parsing if the carrier board and the module
# family of MACHINE do not match.
FORECR_DTB_SOM_CHECK = "${@bb.fatal('conf/forecr-config.inc: FORECR_CARRIER_BOARD_TYPE \"%s\" is designed for %s modules, but MACHINE \"%s\" is a different module family (p3701 = AGX Orin, p3767 = Orin NX/Nano).' % (d.getVar('FORECR_CARRIER_BOARD_TYPE'), d.getVarFlag('FORECR_BOARD_SOM', d.getVar('FORECR_CARRIER_BOARD_TYPE')), d.getVar('MACHINE'))) if (d.getVarFlag('FORECR_BOARD_SOM', d.getVar('FORECR_CARRIER_BOARD_TYPE') or '') or '') not in d.getVar('FORECR_DTB_MODULE') else ''}"

KERNEL_DEVICETREE ?= "tegra234-${FORECR_DTB_MODULE}-nv${@'-super' if d.getVar('FORECR_DTB_SUPER') == '1' else ''}-${FORECR_DTB_BOARD_PART}${FORECR_DTB_SOM_CHECK}.dtb"

# ODMDATA for the boards that need a custom value. Boards that are not listed
# here (DSBOARD-AGXMAX, DSBOARD-AGXS, DSBOARD-NX2, RAIBOARD-AGX) use the
# ODMDATA default of the selected MACHINE.
#
# The value is applied through a per-board override so that boards without an
# entry are left untouched.
MACHINEOVERRIDES:append = ":forecr-board-${@(d.getVar('FORECR_CARRIER_BOARD_TYPE') or '').lower()}"

ODMDATA:forecr-board-dsboard-agx      = "gbe-uphy-config-0,hsstp-lane-map-3,hsio-uphy-config-0,nvhs-uphy-config-0"
ODMDATA:forecr-board-dsboard-ornx     = "gbe-uphy-config-9,hsstp-lane-map-3,hsio-uphy-config-0"
ODMDATA:forecr-board-dsboard-ornx-lan = "gbe-uphy-config-9,hsstp-lane-map-3,hsio-uphy-config-0"
ODMDATA:forecr-board-dsboard-ornxs    = "gbe-uphy-config-9,hsstp-lane-map-3,hsio-uphy-config-0"
ODMDATA:forecr-board-milboard-agx     = "gbe-uphy-config-0,hsstp-lane-map-3,hsio-uphy-config-16,nvhs-uphy-config-0"
ODMDATA:forecr-board-milboard-agxmax  = "gbe-uphy-config-22,hsstp-lane-map-3,nvhs-uphy-config-0,hsio-uphy-config-16,gbe0-enable-10g"
ODMDATA:forecr-board-milboard-ornx    = "gbe-uphy-config-9,hsstp-lane-map-3,hsio-uphy-config-0"
ODMDATA:forecr-board-raiboard-ornx    = "gbe-uphy-config-9,hsstp-lane-map-3,hsio-uphy-config-0"
