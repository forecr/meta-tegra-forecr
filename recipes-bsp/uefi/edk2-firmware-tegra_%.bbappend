# Replace the NVIDIA boot logo of the UEFI firmware with the FORECR logo.
#
# Enabled by default. To keep the NVIDIA logo add this to local.conf:
#   FORECR_UEFI_LOGO = "0"
FORECR_UEFI_LOGO ??= "1"

FILESEXTRAPATHS:prepend := "${THISDIR}/edk2-firmware-tegra:"

# Only fetch the logo files when they are used.
SRC_URI += "${@bb.utils.contains('FORECR_UEFI_LOGO', '1', \
    'file://forecrblack480.bmp file://forecrblack720.bmp file://forecrblack1080.bmp', \
    '', d)}"

do_configure:append() {
    if [ "${FORECR_UEFI_LOGO}" = "1" ]; then
        install -m 0644 ${WORKDIR}/forecrblack480.bmp  ${S}/../edk2-nvidia/Silicon/NVIDIA/Drivers/Logo/nvidiagray480.bmp
        install -m 0644 ${WORKDIR}/forecrblack720.bmp  ${S}/../edk2-nvidia/Silicon/NVIDIA/Drivers/Logo/nvidiagray720.bmp
        install -m 0644 ${WORKDIR}/forecrblack1080.bmp ${S}/../edk2-nvidia/Silicon/NVIDIA/Drivers/Logo/nvidiagray1080.bmp
        install -m 0644 ${WORKDIR}/forecrblack720.bmp  ${S}/../edk2-nvidia/Silicon/NVIDIA/Drivers/Logo/nvidiablack-1036x864.bmp
    fi
}
