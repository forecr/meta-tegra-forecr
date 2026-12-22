# Optional AI / container software for the image (CUDA, cuDNN, TensorRT,
# Docker, DeepStream).
#
# This file is loaded by conf/layer.conf. Nothing is added to an image unless
# FORECR_AI_FEATURES is set in local.conf, e.g.
#
#   FORECR_AI_FEATURES = "cuda cudnn tensorrt docker deepstream"
#
# The features are described by the tables below. The Python helpers in
# lib/forecr/config.py read them, check the selection and add the packages to
# the images built from core-image (CORE_IMAGE_EXTRA_INSTALL), e.g.
# core-image-base, core-image-sato and core-image-weston. For another image
# recipe add the packages to IMAGE_INSTALL there.
#
# To add a feature, add one line to each table that applies to it:
#
#   FORECR_AI_PACKAGES[<feature>]        packages installed into the image
#   FORECR_AI_IMPLIES[<feature>]         features that are selected with it
#   FORECR_AI_DISTRO_FEATURES[<feature>] DISTRO_FEATURES it needs
#   FORECR_AI_LAYER[<feature>]           layers (BBFILE_COLLECTIONS names) that
#                                        have to be in bblayers.conf, besides
#                                        the ones those layers depend on

# No feature by default.
FORECR_AI_FEATURES ??= ""

# CUDA runtime libraries (CUDA 12.6 of JetPack 6.2).
FORECR_AI_PACKAGES[cuda] = "cuda-libraries"

# cuDNN and TensorRT (with the trtexec tool) for the same JetPack release.
FORECR_AI_PACKAGES[cudnn] = "cudnn"
FORECR_AI_PACKAGES[tensorrt] = "tensorrt-core tensorrt-trtexec"
FORECR_AI_IMPLIES[cudnn] = "cuda"
FORECR_AI_IMPLIES[tensorrt] = "cuda"

# Docker with the NVIDIA container runtime (nvidia-docker, which brings the
# docker engine and the NVIDIA container toolkit). It needs the
# meta-virtualization layer and the "virtualization" distro feature.
# The container images of NVIDIA expect CUDA, cuDNN and TensorRT from the
# host, so they are selected with it.
FORECR_AI_PACKAGES[docker] = "nvidia-docker"
FORECR_AI_IMPLIES[docker] = "cuda cudnn tensorrt"
FORECR_AI_DISTRO_FEATURES[docker] = "virtualization seccomp"
FORECR_AI_LAYER[docker] = "virtualization-layer"

# DeepStream 7.1 from meta-tegra-community, with the NVIDIA GStreamer sink
# plugins that its pipelines use. It also needs meta-networking (mosquitto),
# next to meta-oe and meta-python that meta-tegra-community depends on. "deepstream-samples" adds the sample apps and
# their data, "deepstream-python" the Python bindings (pyds).
# civetweb (meta-networking) is added by hand: the nvmultiurisrcbin plugin of
# DeepStream needs libcivetweb.so.1, but the DeepStream recipe does not depend on it.
FORECR_AI_PACKAGES[deepstream] = "deepstream-7.1 civetweb gstreamer1.0-plugins-nveglgles gstreamer1.0-plugins-nvvideosinks"
FORECR_AI_IMPLIES[deepstream] = "cuda cudnn tensorrt"
FORECR_AI_LAYER[deepstream] = "tegra-community networking-layer"

FORECR_AI_PACKAGES[deepstream-samples] = "deepstream-7.1-samples"
FORECR_AI_IMPLIES[deepstream-samples] = "deepstream"

FORECR_AI_PACKAGES[deepstream-python] = "deepstream-7.1-pyds"
FORECR_AI_IMPLIES[deepstream-python] = "deepstream"

# Apply the selection. ":append" is used on purpose: it also works when
# local.conf assigns these variables with "=".
CORE_IMAGE_EXTRA_INSTALL:append = "${@forecr.config.ai_packages(d)}"
DISTRO_FEATURES:append = "${@forecr.config.ai_distro_features(d)}"
