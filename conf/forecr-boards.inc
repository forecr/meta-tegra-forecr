# Data for the FORECR carrier boards: one block per board.
#
# This file is loaded by conf/layer.conf. It only defines data; nothing here
# changes a build by itself. The values are used by
#   - conf/forecr-config.inc (KERNEL_DEVICETREE and ODMDATA, through
#     lib/forecr/config.py),
#   - the kernel recipe (KBUILD_DEFCONFIG).
#
# To support a new carrier board copy one block and adjust it:
#
#   FORECR_DTB_BOARD[<BOARD>]       board part of the device tree name,
#                                   tegra234-<module>-nv[-super]-<this>.dtb
#   FORECR_BOARD_SOM[<BOARD>]       module family the board is designed for:
#                                   p3701 = Jetson AGX Orin,
#                                   p3767 = Jetson Orin NX / Orin Nano
#   FORECR_KBUILD_DEFCONFIG[<BOARD>] kernel defconfig
#   ODMDATA:forecr-board-<board>    ODMDATA of the board (lower case name).
#                                   Optional: without it the board keeps the
#                                   ODMDATA default of the selected MACHINE.
#
# The bootloader (pinmux/gpio) files of a board are in
# recipes-bsp/tegra-binaries/files/<BOARD>/.

# FORECR_CARRIER_BOARD_TYPE selects one of the boards below. The default
# "JETSON" means "no FORECR carrier board": the layer then adds no bootloader
# (pinmux/gpio) files, no board device tree, no ODMDATA and no board specific
# bootfiles changes, so the same layer can build stock NVIDIA devkit images (the
# kernel and device tree sources of the layer are still used). For such a build
# do not "require conf/forecr-config.inc" in local.conf.
FORECR_CARRIER_BOARD_TYPE ??= "JETSON"

# Machine names that do not follow the pXXXX-XXXX-pXXXX-XXXX naming scheme, and
# the module part of their device tree names.
FORECR_DTB_MODULE_ALIAS[jetson-agx-orin-devkit] = "p3737-0000+p3701-0000"
FORECR_DTB_MODULE_ALIAS[jetson-agx-orin-devkit-industrial] = "p3737-0000+p3701-0008"

# DSBOARD-AGX
FORECR_DTB_BOARD[DSBOARD-AGX] = "dsboard-agx-base"
FORECR_BOARD_SOM[DSBOARD-AGX] = "p3701"
FORECR_KBUILD_DEFCONFIG[DSBOARD-AGX] = "dsboard_agx_defconfig"
ODMDATA:forecr-board-dsboard-agx = "gbe-uphy-config-0,hsstp-lane-map-3,hsio-uphy-config-0,nvhs-uphy-config-0"

# DSBOARD-AGXMAX
FORECR_DTB_BOARD[DSBOARD-AGXMAX] = "dsboard-agxmax-base"
FORECR_BOARD_SOM[DSBOARD-AGXMAX] = "p3701"
FORECR_KBUILD_DEFCONFIG[DSBOARD-AGXMAX] = "dsboard_agx_defconfig"
# ODMDATA: machine default

# DSBOARD-AGXS
FORECR_DTB_BOARD[DSBOARD-AGXS] = "dsboard-agxs-base"
FORECR_BOARD_SOM[DSBOARD-AGXS] = "p3701"
FORECR_KBUILD_DEFCONFIG[DSBOARD-AGXS] = "dsboard_agx_defconfig"
# ODMDATA: machine default

# DSBOARD-NX2
FORECR_DTB_BOARD[DSBOARD-NX2] = "dsboard-nx2"
FORECR_BOARD_SOM[DSBOARD-NX2] = "p3767"
FORECR_KBUILD_DEFCONFIG[DSBOARD-NX2] = "dsboard_nx2_defconfig"
# ODMDATA: machine default

# DSBOARD-ORNX
FORECR_DTB_BOARD[DSBOARD-ORNX] = "dsboard-ornx"
FORECR_BOARD_SOM[DSBOARD-ORNX] = "p3767"
FORECR_KBUILD_DEFCONFIG[DSBOARD-ORNX] = "dsboard_ornx_defconfig"
ODMDATA:forecr-board-dsboard-ornx = "gbe-uphy-config-9,hsstp-lane-map-3,hsio-uphy-config-0"

# DSBOARD-ORNX-LAN
FORECR_DTB_BOARD[DSBOARD-ORNX-LAN] = "dsboard-ornx-lan-base"
FORECR_BOARD_SOM[DSBOARD-ORNX-LAN] = "p3767"
FORECR_KBUILD_DEFCONFIG[DSBOARD-ORNX-LAN] = "dsboard_ornx_defconfig"
ODMDATA:forecr-board-dsboard-ornx-lan = "gbe-uphy-config-9,hsstp-lane-map-3,hsio-uphy-config-0"

# DSBOARD-ORNXS
FORECR_DTB_BOARD[DSBOARD-ORNXS] = "dsboard-ornxs-base"
FORECR_BOARD_SOM[DSBOARD-ORNXS] = "p3767"
FORECR_KBUILD_DEFCONFIG[DSBOARD-ORNXS] = "dsboard_ornx_defconfig"
ODMDATA:forecr-board-dsboard-ornxs = "gbe-uphy-config-9,hsstp-lane-map-3,hsio-uphy-config-0"

# MILBOARD-AGX
FORECR_DTB_BOARD[MILBOARD-AGX] = "milboard-agx-base"
FORECR_BOARD_SOM[MILBOARD-AGX] = "p3701"
FORECR_KBUILD_DEFCONFIG[MILBOARD-AGX] = "milboard_agx_defconfig"
ODMDATA:forecr-board-milboard-agx = "gbe-uphy-config-0,hsstp-lane-map-3,hsio-uphy-config-16,nvhs-uphy-config-0"

# MILBOARD-AGXMAX
FORECR_DTB_BOARD[MILBOARD-AGXMAX] = "milboard-agxmax-base"
FORECR_BOARD_SOM[MILBOARD-AGXMAX] = "p3701"
FORECR_KBUILD_DEFCONFIG[MILBOARD-AGXMAX] = "milboard_agx_defconfig"
ODMDATA:forecr-board-milboard-agxmax = "gbe-uphy-config-22,hsstp-lane-map-3,nvhs-uphy-config-0,hsio-uphy-config-16,gbe0-enable-10g"

# MILBOARD-ORNX
FORECR_DTB_BOARD[MILBOARD-ORNX] = "milboard-ornx-base"
FORECR_BOARD_SOM[MILBOARD-ORNX] = "p3767"
FORECR_KBUILD_DEFCONFIG[MILBOARD-ORNX] = "milboard_ornx_defconfig"
ODMDATA:forecr-board-milboard-ornx = "gbe-uphy-config-9,hsstp-lane-map-3,hsio-uphy-config-0"

# RAIBOARD-AGX
FORECR_DTB_BOARD[RAIBOARD-AGX] = "raiboard-agx-base"
FORECR_BOARD_SOM[RAIBOARD-AGX] = "p3701"
FORECR_KBUILD_DEFCONFIG[RAIBOARD-AGX] = "raiboard_agx_defconfig"
# ODMDATA: machine default

# RAIBOARD-ORNX
FORECR_DTB_BOARD[RAIBOARD-ORNX] = "raiboard-ornx-base"
FORECR_BOARD_SOM[RAIBOARD-ORNX] = "p3767"
FORECR_KBUILD_DEFCONFIG[RAIBOARD-ORNX] = "raiboard_ornx_defconfig"
ODMDATA:forecr-board-raiboard-ornx = "gbe-uphy-config-9,hsstp-lane-map-3,hsio-uphy-config-0"
