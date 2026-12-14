# Same kernel tree as the kernel recipe, defined once in conf/layer.conf.
SRC_URI += "git://${FORECR_KERNEL_URI};protocol=https;branch=${FORECR_KERNEL_BRANCH};name=forecr-dts;destsuffix=forecr-dts"
SRCREV_forecr-dts = "${FORECR_KERNEL_SRCREV}"

INSANE_SKIP:nvidia-kernel-oot-devicetrees += "buildpaths"

do_unpack[postfuncs] += "replace_t23x_nv_public"

python replace_t23x_nv_public () {
    import shutil, os

    workdir = d.getVar('WORKDIR')
    src = os.path.join(workdir, 'forecr-dts', 'hardware', 'nvidia', 't23x', 'nv-public')
    dst = os.path.join(workdir, d.getVar('BP'), 'hardware', 'nvidia', 't23x', 'nv-public')

    if not os.path.isdir(src):
        bb.fatal("forecr t23x/nv-public tree not found at %s" % src)

    if os.path.exists(dst):
        shutil.rmtree(dst)
    shutil.copytree(src, dst)
}
