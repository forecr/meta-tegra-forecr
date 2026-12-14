# The kernel tree is defined once in conf/layer.conf (FORECR_KERNEL_*).
SRCBRANCH = "${FORECR_KERNEL_BRANCH}"
SRCREV = "${FORECR_KERNEL_SRCREV}"
KBRANCH = "${SRCBRANCH}"
SRC_REPO = "${FORECR_KERNEL_URI};protocol=https"

FORECR_CARRIER_BOARD_TYPE ??= "JETSON"

# Kernel defconfig of the carrier board, see FORECR_KBUILD_DEFCONFIG in
# conf/forecr-boards.inc ("defconfig" when no FORECR board is selected).
KBUILD_DEFCONFIG = "${@forecr.config.kbuild_defconfig(d)}"

do_replace_kernel_src_files() {
	mkdir -p ${S}/../git_tmp
	mv ${S}/* ${S}/../git_tmp/
	mv ${S}/../git_tmp/kernel/kernel-jammy-src/* ${S}/
	rm -r ${S}/../git_tmp
}
addtask replace_kernel_src_files after do_validate_branches before do_patch
