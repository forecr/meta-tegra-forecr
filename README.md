# meta-tegra-forecr

This layer adds support for the forecr carrier boards for NVIDIA Jetson Orin modules
on top of [meta-tegra](https://github.com/OE4T/meta-tegra). You choose the Jetson
module with `MACHINE` and the carrier board with `FORECR_CARRIER_BOARD_TYPE`; the
layer then selects the matching kernel configuration, device tree, `ODMDATA` and
bootloader (pinmux / gpio) files automatically.

Please see the corresponding sections below for details.

# Table of Contents

- I. Dependencies and tested versions
- II. Quick start
- III. Choosing the MACHINE and the carrier board
- IV. Configuration variables
- V. Building and flashing
- VI. Optional software (CUDA, cuDNN, TensorRT, Docker, DeepStream)
- VII. Building without a forecr carrier board
- VIII. Moving to another L4T release
- IX. Troubleshooting
- X. Patches


## I. Dependencies and tested versions

```
  URI: git://git.yoctoproject.org/poky.git
  branch: scarthgap

  URI: https://github.com/OE4T/meta-tegra.git
  branch: scarthgap
```

The layer is tested with:

| Component  | Version                              |
| ---------- | ------------------------------------ |
| L4T        | R36.5.0 (JetPack-6.2.2)              |
| meta-tegra | commit `a54b81a1` (scarthgap)        |
| poky       | commit `9916b7471e` (scarthgap)      |

The layer depends on meta-tegra and the build stops with an error if meta-tegra is
not part of the configuration. When meta-tegra provides a different L4T release,
a warning is shown (see [VIII](#viii-moving-to-another-l4t-release)).


## II. Quick start

Install the Yocto dependencies on Ubuntu:
```bash
sudo apt-get install -y gawk wget git-core diffstat unzip texinfo gcc-multilib build-essential chrpath socat libsdl1.2-dev xterm zstd
```

The script `build_bitbake.sh` does the steps below for you: it checks the host
packages, clones poky and meta-tegra at the tested commits, creates the build
directory from the template, sets the board and the machine, shows the selected
device tree and `ODMDATA`, and starts the build. It must be run as a normal user from a checkout of this layer, and the layer must be in
the directory where poky and meta-tegra should be:
```bash
./build_bitbake.sh <BOARD> <MACHINE> [target]
./build_bitbake.sh DSBOARD-AGX p3737-0000-p3701-0004
./build_bitbake.sh -h
```
The default target is `core-image-base`. Use `-n` to only prepare and check the
build directory, `-y` to install missing host packages without asking and `-b` to
choose the build directory. The default is `build-<board>-<machine>` next to the
layer. To enter a build directory again in a new shell run
`source <build directory>/env_setup.sh`. The board and machine combinations are
listed in [section III](#iii-choosing-the-machine-and-the-carrier-board).

To set up everything by hand instead, create a working directory and download the layers. The three repositories must be
in the same directory:
```bash
YOCTO_DIR=/home/$USER/yocto-tegra
mkdir $YOCTO_DIR
cd $YOCTO_DIR

export BRANCH="scarthgap"
git clone -b ${BRANCH} https://git.yoctoproject.org/poky
git clone -b ${BRANCH} https://github.com/OE4T/meta-tegra.git
git clone -b ${BRANCH} https://github.com/forecr/meta-tegra-forecr.git
```

[Optional] If you have version incompatibility between the Git repositories, restore
the tested commits from [section I](#i-dependencies-and-tested-versions):
```bash
cd meta-tegra/ && git checkout a54b81a1 && cd ..
cd poky/ && git checkout 9916b7471e && cd ..
```

Initialize the build environment with the template of this layer. It creates
`build/conf/local.conf` and `build/conf/bblayers.conf` with all layers and settings
the forecr boards need:
```bash
TEMPLATECONF=$PWD/meta-tegra-forecr/conf/templates/test . poky/oe-init-build-env build
```

Open `build/conf/local.conf` and set the two lines of section 1 that describe your
hardware (the file explains every setting in comments):
```
MACHINE ?= "p3737-0000-p3701-0004"
FORECR_CARRIER_BOARD_TYPE ?= "MILBOARD-AGX"
```
The valid combinations are listed in [section III](#iii-choosing-the-machine-and-the-carrier-board).

Downloads and the sstate cache are stored next to the layers, in
`$YOCTO_DIR/downloads` and `$YOCTO_DIR/sstate_dir`, so every build directory of the
workspace shares them. To use one cache for several workspaces (or for several
users of one machine), set `FORECR_CACHE_DIR` in `local.conf`, for example
`FORECR_CACHE_DIR = "/srv/yocto"`. For the previous location use
`FORECR_CACHE_DIR = "/home/${USER}/Yocto"`; the directory names are the same, so
the existing cache is found again. Several users that share a directory need
write access to it for all of them (for example a common group).

Without the template (plain `oe-init-build-env`), add the layers in this order and copy
`meta-tegra-forecr/conf/templates/test/local.conf.sample` over `conf/local.conf`:
```bash
bitbake-layers add-layer ../meta-tegra ../meta-tegra-forecr
```

Then build an image, see [section V](#v-building-and-flashing).


## III. Choosing the MACHINE and the carrier board

`MACHINE` selects the Jetson module and `FORECR_CARRIER_BOARD_TYPE` the carrier
board. A carrier board only works with the module family it is designed for:

| Module family            | MACHINE                                                                                                                | FORECR_CARRIER_BOARD_TYPE                                                                          |
| ------------------------ | ---------------------------------------------------------------------------------------------------------------------- | -------------------------------------------------------------------------------------------------- |
| Jetson AGX Orin (`p3701`) | `p3737-0000-p3701-0004`<br> `p3737-0000-p3701-0005`<br> `jetson-agx-orin-devkit`<br> `jetson-agx-orin-devkit-industrial` | `DSBOARD-AGX`<br> `DSBOARD-AGXMAX`<br> `DSBOARD-AGXS`<br> `MILBOARD-AGX`<br> `MILBOARD-AGXMAX`<br> `RAIBOARD-AGX` |
| Jetson Orin NX / Nano (`p3767`) | `p3768-0000-p3767-0000`<br> `p3768-0000-p3767-0001`<br> `p3768-0000-p3767-0003`<br> `p3768-0000-p3767-0004` | `DSBOARD-NX2`<br> `DSBOARD-ORNX`<br> `DSBOARD-ORNX-LAN`<br> `DSBOARD-ORNXS`<br> `MILBOARD-ORNX`<br> `RAIBOARD-ORNX` |

Every combination of a row exists as a device tree in the kernel tree of the layer.
Any other combination is rejected when BitBake parses the configuration.

The board names and everything that belongs to them are defined in
[conf/forecr-boards.inc](conf/forecr-boards.inc), one block per board.

### What is selected automatically

With `MACHINE` and `FORECR_CARRIER_BOARD_TYPE` set, `require conf/forecr-config.inc`
(already in the template) selects:

- **`KERNEL_DEVICETREE`**: `tegra234-<module>-nv-<board>.dtb`, where `<module>` is
  derived from `MACHINE`. For example:

  | MACHINE                  | FORECR_CARRIER_BOARD_TYPE | KERNEL_DEVICETREE                                          |
  | ------------------------ | ------------------------- | ---------------------------------------------------------- |
  | `p3737-0000-p3701-0004`  | `DSBOARD-AGX`             | `tegra234-p3737-0000+p3701-0004-nv-dsboard-agx-base.dtb`   |
  | `p3737-0000-p3701-0005`  | `DSBOARD-AGXMAX`          | `tegra234-p3737-0000+p3701-0005-nv-dsboard-agxmax-base.dtb` |

- **`ODMDATA`**: the value of the carrier board, for the boards that need a custom
  one. `DSBOARD-AGXMAX`, `DSBOARD-AGXS`, `DSBOARD-NX2` and `RAIBOARD-AGX` keep the
  default of the selected `MACHINE`.
- **Kernel configuration** (`KBUILD_DEFCONFIG`) of the board.
- **Bootloader files** (pinmux / gpio) of the board, from
  `recipes-bsp/tegra-binaries/files/<board>/`.

For older revisions of two boards a second set of pinmux files exists. Select it
with `FORECR_PINMUX_POST_CONFIG`:

| FORECR_CARRIER_BOARD_TYPE | FORECR_PINMUX_POST_CONFIG |
| ------------------------- | ------------------------- |
| `DSBOARD-AGXMAX`          | `-BEFORE-REV12`           |
| `MILBOARD-AGX`            | `-BEFORE-REV121`          |


## IV. Configuration variables

Set these in `local.conf`.

| Variable                    | Default                      | Description |
| --------------------------- | ---------------------------- | ----------- |
| `MACHINE`                   | -                            | Jetson module, see [section III](#iii-choosing-the-machine-and-the-carrier-board). |
| `FORECR_CARRIER_BOARD_TYPE` | `JETSON`                     | Carrier board. `JETSON` means no forecr carrier board, see [section VII](#vii-building-without-a-forecr-carrier-board). |
| `FORECR_PINMUX_POST_CONFIG` | empty                        | Pinmux files of an older board revision, see [section III](#what-is-selected-automatically). |
| `FORECR_DTB_SUPER`          | `0`                          | `1` selects the `-nv-super` device trees. Only available for Orin NX / Orin Nano modules. |
| `FORECR_UEFI_LOGO`          | `1`                          | `1` replaces the NVIDIA logo of the UEFI firmware with the forecr logo, `0` keeps the NVIDIA logo. |
| `FORECR_AI_FEATURES`         | empty                        | Optional software in the image, see [section VI](#vi-optional-software-cuda-cudnn-tensorrt-docker-deepstream). |
| `FORECR_CACHE_DIR`          | `$YOCTO_DIR`                 | Directory of `downloads` (`DL_DIR`) and `sstate_dir` (`SSTATE_DIR`). Set in the template, see [section II](#ii-quick-start). |
| `FORECR_PRODUCTION`         | `0`                          | Set in the template. `1` builds without `debug-tweaks` (no passwordless root login); add a root password or SSH key then. |
| `FORECR_KERNEL_URI`         | `github.com/forecr/forecr_xavier_kernel.git` | Repository of the kernel and device trees. |
| `FORECR_KERNEL_BRANCH`      | `JetPack-6.2.2`              | Branch of that repository. |
| `FORECR_KERNEL_SRCREV`      | pinned commit                | Commit of that repository. The kernel and the device trees always use the same one. |
| `FORECR_L4T_VERSION`        | `36.5.0`                     | L4T release the layer is tested with, only used for the warning in [section VIII](#viii-moving-to-another-l4t-release). |

The `FORECR_KERNEL_*` variables can be changed to build another kernel tree, for
example your own fork:
```
FORECR_KERNEL_URI = "github.com/<user>/forecr_xavier_kernel.git"
FORECR_KERNEL_BRANCH = "my-branch"
FORECR_KERNEL_SRCREV = "<commit>"
```

### Overriding the automatic selection

Use these lines only for special cases:
```
# after the "require conf/forecr-config.inc" line
KERNEL_DEVICETREE = "<device tree>.dtb"

ODMDATA:forcevariable = "<ODMDATA>"
```


## V. Building and flashing

Build one of the images, for example `bitbake core-image-base`:

| Image                     | Contents                                          |
| ------------------------- | ------------------------------------------------- |
| `core-image-minimal`      | Smallest console image                            |
| `core-image-base`         | Console image with more hardware support          |
| `core-image-full-cmdline` | Console image with the usual command line tools   |
| `core-image-x11`          | Basic X11 desktop                                 |
| `core-image-sato`         | X11 desktop (Sato)                                |
| `core-image-sato-dev`     | Sato with development tools on the target         |
| `core-image-weston`       | Wayland desktop (Weston)                          |

These are the images of Poky that resolve with the settings of the template
(checked with `bitbake -g`; not every image was built and run on a board). The
packages of [section VI](#vi-optional-software-cuda-cudnn-tensorrt-docker-deepstream)
are added to all of them.

The template builds the `tegraflash` image type. The result is in
`build/tmp/deploy/images/<MACHINE>/` as
`<image>-<MACHINE>.rootfs.tegraflash.tar.<compression>`.

The flash command depends on where the root filesystem is stored:

| Root filesystem     | Flash command (from the unpacked directory)     |
| ------------------- | ----------------------------------------------- |
| On-board eMMC       | `sudo ./doflash.sh`                             |
| NVMe or USB storage | `sudo ./initrd-flash`                           |

NVMe is the default boot device of these machines in meta-tegra, so use
`initrd-flash` with them: `p3768-0000-p3767-0000`, `p3768-0000-p3767-0001`,
`p3768-0000-p3767-0003` and `p3768-0000-p3767-0004`. The AGX Orin machines
(`p3737-0000-p3701-*`, `jetson-agx-orin-devkit*`) default to the on-board eMMC.

To change the boot device of a machine, set `TNSPEC_BOOTDEV` for it in `local.conf`
(`sda1` for a USB drive), and build again before flashing:
```
TNSPEC_BOOTDEV:<MACHINE> = "nvme0n1p1"
```

To flash the device:

1. Disable the automatic mounting of removable media on the development host
   (required for `initrd-flash`, recommended for `doflash.sh`):
   ```bash
   gsettings set org.gnome.desktop.media-handling automount false
   gsettings set org.gnome.desktop.media-handling automount-open false
   ```
   For `initrd-flash` the host also needs `sgdisk` (package `gdisk`) and `udisksctl`
   (package `udisks2`).
2. Unpack the package into an empty directory, using `tar` from a terminal:
   ```bash
   mkdir ~/tegraflash && cd ~/tegraflash
   tar -x -f <path to the .tegraflash.tar file>
   ```
3. Connect the board to the development host with a USB cable and put it into
   recovery mode. The procedure depends on the carrier board, see its manual. The
   device is in recovery mode when `lsusb -d 0955:` lists it.
4. Run the command from the table above, from the unpacked directory. For
   `initrd-flash` the target exports its storage to the host over USB and the
   script writes the image. Wait until it reports the final status; the board
   reboots by itself.

Flash from a Linux host directly, not from a virtual machine. The
[meta-tegra flashing guide](https://github.com/OE4T/meta-tegra/blob/scarthgap/docs/Flashing-the-Jetson-Dev-Kit.md)
describes the prerequisites (for example `dtc`) and how to avoid `sudo`; the
[initrd flashing](https://github.com/OE4T/meta-tegra/blob/scarthgap/docs/initrd-flashing-support.md)
page describes the NVMe / USB flow in detail.


## VI. Optional software (CUDA, cuDNN, TensorRT, Docker, DeepStream)

Nothing of this is in the image by default. Select what you need with
`FORECR_AI_FEATURES` in `local.conf`, as a list separated by spaces:
```
FORECR_AI_FEATURES = "cuda cudnn tensorrt docker deepstream"
```

| Feature              | Installs                                                        | Also selects                | Extra layers (besides meta-tegra) |
| -------------------- | --------------------------------------------------------------- | --------------------------- | --------------------------------- |
| `cuda`               | CUDA 12.6 runtime libraries (`cuda-libraries`)                  | -                           | -                                 |
| `cudnn`              | cuDNN 9.3                                                       | `cuda`                      | -                                 |
| `tensorrt`           | TensorRT 10.3 and `trtexec`                                     | `cuda`                      | -                                 |
| `docker`             | Docker with the NVIDIA container runtime (`nvidia-docker`)      | `cuda cudnn tensorrt`       | meta-virtualization, meta-oe, meta-python, meta-networking, meta-filesystems |
| `deepstream`         | DeepStream 7.1 and the NVIDIA GStreamer sink plugins            | `cuda cudnn tensorrt`       | meta-tegra-community, meta-oe, meta-python, meta-networking |
| `deepstream-samples` | the DeepStream sample applications and their data               | `deepstream`                | as `deepstream`                   |
| `deepstream-python`  | the DeepStream Python bindings (`pyds`)                         | `deepstream`                | as `deepstream`                   |

`docker` also adds `virtualization` to `DISTRO_FEATURES`. The packages are added
to images built from `core-image` (`core-image-base`, `core-image-sato`,
`core-image-weston`). For another image recipe add the packages of the table to
its `IMAGE_INSTALL`. The features are defined in
[conf/forecr-ai.inc](conf/forecr-ai.inc).

### With build_bitbake.sh

The `-f` option writes the list into `local.conf`, clones the layers that the
features need and adds them to the build:
```bash
./meta-tegra-forecr/build_bitbake.sh -f "cuda cudnn tensorrt deepstream" DSBOARD-AGX p3737-0000-p3701-0004
```
Without `-f` the list in `local.conf` is not changed.

### Without the script

Clone the extra layers next to the others, on the `scarthgap` branch, and add them
to the build:
```bash
cd $YOCTO_DIR
git clone -b scarthgap https://git.openembedded.org/meta-openembedded
git clone -b scarthgap https://github.com/OE4T/meta-tegra-community.git      # deepstream
git clone -b scarthgap https://git.yoctoproject.org/meta-virtualization      # docker

cd build
bitbake-layers add-layer ../meta-openembedded/meta-oe ../meta-openembedded/meta-python ../meta-openembedded/meta-networking
bitbake-layers add-layer ../meta-tegra-community                             # deepstream
bitbake-layers add-layer ../meta-openembedded/meta-filesystems ../meta-virtualization   # docker
```
If a layer is missing, BitBake stops while parsing and names it (see
[section IX](#ix-troubleshooting)).

### Notes

- The versions are those of JetPack 6.2 for L4T 36.5. DeepStream 7.1 comes from
  meta-tegra-community; this layer does not check that NVIDIA supports it with
  every L4T 36.5 release.
- `docker` needs a kernel with namespaces, cgroups, overlayfs, veth and bridge
  support. The defconfigs of the boards contain the main options, but run
  Docker's `check-config.sh` on the board after the first boot.
- The meta-tegra-community and meta-openembedded commits that `build_bitbake.sh`
  uses are the ones the layer was checked with: meta-tegra-community `7bb9a44`,
  meta-openembedded `6bfefb82b3` and meta-virtualization `d14f92df`.
  Keep meta-openembedded at that commit or older: the DeepStream binaries need
  `libjsoncpp.so.25` (jsoncpp 1.9.5), and newer commits have jsoncpp 1.9.7.


## VII. Building without a forecr carrier board

The same layer can build images for NVIDIA development kits. In `local.conf`:

- set `MACHINE` to a standard meta-tegra machine, for example `jetson-agx-orin-devkit`,
- comment out `FORECR_CARRIER_BOARD_TYPE` (the default is `JETSON`), and
- comment out the `require conf/forecr-config.inc` line.

Without a forecr carrier board the layer adds no board bootloader files and no board
device tree or `ODMDATA`, and keeps the CVB EEPROM setting of NVIDIA. It still uses the
kernel and device tree sources of the layer, and it still replaces the UEFI logo
unless `FORECR_UEFI_LOGO = "0"` is set.


## VIII. Moving to another L4T release

The bootloader files of the boards and the kernel tree belong to one L4T release
(see [section I](#i-dependencies-and-tested-versions)). If meta-tegra provides a
different release, BitBake shows this warning:

```
meta-tegra-forecr is tested with L4T-36.5.0, but meta-tegra provides L4T <version>. ...
```

The build may still work, but nothing has been verified. When you move the layer to a
new release, update these together:

- `FORECR_L4T_VERSION` in `conf/layer.conf`,
- `FORECR_KERNEL_*` in `conf/layer.conf`: the kernel tree for that release,
- the bootloader files in `recipes-bsp/tegra-binaries/files/` (compare them with the
  files of the new NVIDIA release),
- the meta-tegra and poky commits in [section I](#i-dependencies-and-tested-versions).


## IX. Troubleshooting

BitBake stops while parsing the configuration with one of these messages:

| Message                                                                                  | Cause and solution |
| ---------------------------------------------------------------------------------------- | ------------------ |
| `FORECR_CARRIER_BOARD_TYPE "<name>" is not known. Valid values: ...`                     | The board name is wrong. Use one of the listed names, see [section III](#iii-choosing-the-machine-and-the-carrier-board). |
| `FORECR_CARRIER_BOARD_TYPE "<board>" is designed for <family> modules, but MACHINE "<machine>" is a different module family` | The board does not fit the module. Use a `MACHINE` from the same row of the table in [section III](#iii-choosing-the-machine-and-the-carrier-board). |
| `FORECR_CARRIER_BOARD_TYPE is "JETSON" (no FORECR carrier board), so there is nothing to select` | `require conf/forecr-config.inc` is used without a carrier board. Select a board or remove the line, see [section VII](#vii-building-without-a-forecr-carrier-board). |
| `FORECR_DTB_SUPER = "1" is only available for Orin NX / Orin Nano modules`               | Set `FORECR_DTB_SUPER` to `0`, or use an Orin NX / Orin Nano `MACHINE`. |
| `cannot derive the device tree name from MACHINE "<machine>"`                            | The `MACHINE` is not one of the machines in [section III](#iii-choosing-the-machine-and-the-carrier-board). Use one of them, or set `KERNEL_DEVICETREE` manually. |
| `FORECR_AI_FEATURES contains "<name>", which is not known`                                | A feature name is wrong. Use the names of [section VI](#vi-optional-software-cuda-cudnn-tensorrt-docker-deepstream), separated by spaces. |
| `FORECR_AI_FEATURES needs the layer "<layer>" for "<feature>", but it is not in bblayers.conf` | Add the layer, see [section VI](#vi-optional-software-cuda-cudnn-tensorrt-docker-deepstream), or remove the feature. |
| `deepstream-7.1 do_package_qa: ... requires libjsoncpp.so.25()(64bit), but no providers found` | meta-openembedded is too new (jsoncpp 1.9.7). Check out `6bfefb82b3` or older: `git -C ../meta-openembedded checkout 6bfefb82b3`, then build again. |
| `deepstream-app` prints `libv4l2: error attempting to open more than 16 video devices`, then `Error getting capabilities for device '/dev/v4l2-nvdec'` | Not a build problem. The sample config `source30_...` opens 30 hardware decoders, and the V4L2 library allows only 16 per process (the NVDEC hardware has its own limit too). Use a sample with fewer sources, for example `source4_1080p_dec_infer-resnet_tracker_sgie_tiled_display_int8.txt`. |
| `Failed to load plugin ... libnvdsgst_nvmultiurisrcbin.so: libcivetweb.so.1: cannot open shared object file` | `civetweb` is missing in the image. It is part of the `deepstream` feature from this layer version on; rebuild the image. |
| `Layer 'meta-tegra-forecr' depends on layer 'tegra', but this layer is not enabled`      | Add meta-tegra to `bblayers.conf`. |
| `Unable to find file file://<board><pinmux>/bootloader/ ...` | The combination of `FORECR_CARRIER_BOARD_TYPE` and `FORECR_PINMUX_POST_CONFIG` has no bootloader files. Use one of the combinations in [section III](#what-is-selected-automatically). |


## X. Patches

Please submit any patches against the meta-tegra-forecr layer to the maintainer:

Maintainer: [forecr Support Team](mailto:support@forecr.io)
