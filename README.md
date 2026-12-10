This README file contains information on the contents of the meta-tegra-forecr layer.

Please see the corresponding sections below for details.

# Dependencies
```
  URI: git://git.yoctoproject.org/poky.git
  branch: scarthgap

  URI: https://github.com/OE4T/meta-tegra.git
  branch: scarthgap
```

# Patches

Please submit any patches against the meta-tegra-forecr layer to the maintainer:

Maintainer: [forecr Support Team](mailto:support@forecr.io)

# Table of Contents

- I. Adding the meta-tegra-forecr layer to your build
- II. Misc


## I. Adding the meta-tegra-forecr layer to your build

Run 'bitbake-layers add-layer meta-tegra-forecr'

## II. Misc

Use the following command to install Yocto dependencies on Ubuntu
```bash
	$ sudo apt-get install -y gawk wget git-core diffstat unzip texinfo gcc-multilib build-essential chrpath socat libsdl1.2-dev xterm zstd
```

Create a working directory for Yocto
```bash
	$ YOCTO_DIR=/home/$USER/yocto-tegra
	$ mkdir $YOCTO_DIR
```

Select the scarthgap branch
```bash
	$ export BRANCH="scarthgap"
```

Download Yocto's Poky base meta-layer 
```bash
	$ cd $YOCTO_DIR
	$ git clone -b ${BRANCH} https://git.yoctoproject.org/poky
```

Download meta-tegra (contains L4T R36.5.0/JetPack-6.2.2)
```bash
	$ git clone -b ${BRANCH} https://github.com/OE4T/meta-tegra.git
```

Download meta-tegra-forecr
```bash
	$ git clone -b ${BRANCH} https://github.com/forecr/meta-tegra-forecr.git
```

[Optional] If you have version incompatibility between Git repositories, you can restore to these commits
```bash
	$ cd meta-tegra/
	$ git checkout a54b81a1
	$ cd ../
	$ cd poky/
	$ git checkout 9916b7471e
	$ cd ..
```

Initialize the build environment
```bash
	$ source poky/oe-init-build-env build
```
Or initialize the build environment by using the template
```bash
	$ TEMPLATECONF=$PWD/meta-tegra-forecr/conf/templates/test . poky/oe-init-build-env build
```

Update $YOCTO_DIR/build/conf/local.conf and $YOCTO_DIR/build/conf/bblayers.conf files

Build the image with developer tools such as GStreamer, NVIDIA plugins, etc
```bash
	$ bitbake core-image-sato-dev
or
	$ bitbake core-image-weston
or
	$ bitbake core-image-base
```

Disable automatic mounting of removable media before flashing
```bash
	$ gsettings set org.gnome.desktop.media-handling automount false
	$ gsettings set org.gnome.desktop.media-handling automount-open false
```
