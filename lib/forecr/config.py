"""Helpers for conf/forecr-config.inc.

BitBake configuration files can only hold one-line ${@...} expressions. The
decisions that need real if/else logic and comments live here instead, and
conf/forecr-config.inc and the kernel bbappend call them, e.g.

    KERNEL_DEVICETREE ?= "${@forecr.config.device_tree(d)}"

The data itself (which board uses which device tree, module family, kernel
defconfig and ODMDATA) is in conf/forecr-boards.inc, so that is the only file
to edit when a carrier board is added.

Note for maintainers: BitBake finds out which variables an expression depends
on by looking for literal names in d.getVar("NAME") / d.getVarFlag("NAME", ...)
calls inside the public functions of this module (functions whose name does
not start with an underscore). Keep those lookups literal and inside the
public functions, otherwise changing a variable might not trigger a rebuild.
The private _helpers below only work on plain values.
"""

import re

import bb

# FORECR_CARRIER_BOARD_TYPE value that means "no FORECR carrier board".
_NO_BOARD = "JETSON"

# A regular machine name looks like "p3737-0000-p3701-0004": the carrier board
# (p3737-0000) followed by the module (p3701-0004).
_MACHINE_NAME = re.compile(r"(p\d{4}-\d{4})-(p\d{4}-\d{4})")


def device_tree(d):
    """Return the KERNEL_DEVICETREE value for MACHINE and FORECR_CARRIER_BOARD_TYPE.

    Result: tegra234-<module>-nv[-super]-<board>.dtb
    e.g.    tegra234-p3737-0000+p3701-0004-nv-dsboard-agx-base.dtb
    """
    # Inputs (literal names on purpose, see the module docstring).
    machine = d.getVar("MACHINE")
    board = d.getVar("FORECR_CARRIER_BOARD_TYPE")
    use_super = d.getVar("FORECR_DTB_SUPER") == "1"

    # Data from the board tables in conf/forecr-boards.inc.
    module_alias = d.getVarFlag("FORECR_DTB_MODULE_ALIAS", machine)
    known_boards = sorted(d.getVarFlags("FORECR_DTB_BOARD") or {})
    board_part = d.getVarFlag("FORECR_DTB_BOARD", board) if board else None
    board_family = d.getVarFlag("FORECR_BOARD_SOM", board) if board else None

    # Each step stops the parsing with an explanatory error if its input is bad.
    module = _module_name(machine, module_alias)
    board_part = _board_part(board, board_part, known_boards)
    _check_module_family(board, board_family, machine, module)
    _check_super(use_super, machine, module)

    return "tegra234-%s-nv%s-%s.dtb" % (
        module,
        "-super" if use_super else "",
        board_part,
    )


def board_override(d):
    """Return the BitBake override that selects the per-board settings.

    e.g. "forecr-board-dsboard-agx". It is added to MACHINEOVERRIDES, which makes
    the ODMDATA:forecr-board-dsboard-agx = "..." lines of conf/forecr-boards.inc
    apply to that board only. A board without such a line keeps the ODMDATA
    default of its MACHINE.

    An unset board gives "forecr-board-", which matches nothing. The error for
    that case is reported by device_tree().
    """
    return "forecr-board-" + (d.getVar("FORECR_CARRIER_BOARD_TYPE") or "").lower()


def kbuild_defconfig(d):
    """Return the kernel defconfig for FORECR_CARRIER_BOARD_TYPE.

    The defconfig of each board is FORECR_KBUILD_DEFCONFIG[<board>] in
    conf/forecr-boards.inc. Without a FORECR board ("JETSON") the standard
    "defconfig" is used.
    """
    board = d.getVar("FORECR_CARRIER_BOARD_TYPE")
    defconfig = d.getVarFlag("FORECR_KBUILD_DEFCONFIG", board) if board else None
    known_boards = sorted(d.getVarFlags("FORECR_DTB_BOARD") or {})

    if board == _NO_BOARD:
        return "defconfig"

    if defconfig:
        return defconfig

    # A known board without a defconfig is a mistake in conf/forecr-boards.inc.
    # Falling back to "defconfig" here would silently build the wrong kernel.
    if board in known_boards:
        bb.fatal(
            'conf/forecr-boards.inc: FORECR_CARRIER_BOARD_TYPE "%s" has no '
            "FORECR_KBUILD_DEFCONFIG entry" % board
        )

    _unknown_board(board, known_boards)


def bootloader_dir(d):
    """Return the directory with the bootloader files of the selected board.

    The directory is recipes-bsp/tegra-binaries/files/<board><pinmux variant>/.
    It is empty ("") for a build without a FORECR board.
    """
    board = d.getVar("FORECR_CARRIER_BOARD_TYPE")
    pinmux = d.getVar("FORECR_PINMUX_POST_CONFIG") or ""
    known_boards = sorted(d.getVarFlags("FORECR_DTB_BOARD") or {})

    if board == _NO_BOARD:
        return ""

    if board in known_boards:
        # The pinmux variant (e.g. "-BEFORE-REV12") selects the files of an
        # older revision of the board.
        return board + pinmux

    _unknown_board(board, known_boards)


def check_l4t_version(d):
    """Warn when meta-tegra provides another L4T release than the layer is tested with.

    The bootloader files of the boards and the kernel tree belong to one L4T
    release (FORECR_L4T_VERSION in conf/layer.conf). With another release the
    build may still work, but nothing has been verified.
    """
    tested = d.getVar("FORECR_L4T_VERSION")
    actual = d.getVar("L4T_VERSION")
    kernel_branch = d.getVar("FORECR_KERNEL_BRANCH")

    # No L4T_VERSION: not a Tegra machine, nothing to compare.
    if not actual:
        return

    if actual != tested:
        bb.warn(
            "meta-tegra-forecr is tested with L4T %s, but meta-tegra provides L4T %s. "
            "The board bootloader files and the kernel tree (%s) are for L4T %s and "
            "may not work with this release." % (tested, actual, kernel_branch, tested)
        )


def ai_packages(d):
    """Return the packages for FORECR_AI_FEATURES (see conf/forecr-ai.inc), to append.

    A wrong feature name is ignored here and reported once by
    check_ai_features(). Stopping here would repeat the error for every recipe
    that expands the variable.
    """
    # Inputs (literal names on purpose, see the module docstring).
    selected = d.getVar("FORECR_AI_FEATURES")
    known = sorted(d.getVarFlags("FORECR_AI_PACKAGES") or {})
    implies = d.getVarFlags("FORECR_AI_IMPLIES") or {}
    packages = d.getVarFlags("FORECR_AI_PACKAGES") or {}

    features = _ai_features(selected, known, implies, strict=False)
    return _append_words(_unique(p for f in features for p in packages[f].split()))


def ai_distro_features(d):
    """Return the DISTRO_FEATURES that the features of FORECR_AI_FEATURES need, to append."""
    selected = d.getVar("FORECR_AI_FEATURES")
    known = sorted(d.getVarFlags("FORECR_AI_PACKAGES") or {})
    implies = d.getVarFlags("FORECR_AI_IMPLIES") or {}
    needed = d.getVarFlags("FORECR_AI_DISTRO_FEATURES") or {}

    features = _ai_features(selected, known, implies, strict=False)
    return _append_words(_unique(x for f in features for x in needed.get(f, "").split()))


def check_ai_features(d):
    """Stop with an explanatory error when FORECR_AI_FEATURES cannot be built.

    Checks the names of the features and that the layers they need (for
    example meta-virtualization for "docker") are in bblayers.conf.
    """
    selected = d.getVar("FORECR_AI_FEATURES")
    known = sorted(d.getVarFlags("FORECR_AI_PACKAGES") or {})
    implies = d.getVarFlags("FORECR_AI_IMPLIES") or {}
    layers = d.getVarFlags("FORECR_AI_LAYER") or {}
    collections = (d.getVar("BBFILE_COLLECTIONS") or "").split()

    for feature in _ai_features(selected, known, implies, strict=True):
        for layer in (layers.get(feature) or "").split():
            if layer not in collections:
                bb.fatal(
                    'conf/forecr-ai.inc: FORECR_AI_FEATURES needs the layer "%s" for '
                    '"%s", but it is not in bblayers.conf. Add the layer (see '
                    '"Optional software" in README.md), or remove "%s" from '
                    "FORECR_AI_FEATURES." % (layer, feature, feature)
                )


def _unknown_board(board, known_boards):
    """Stop with an explanatory error for a board that is not in the tables."""
    bb.fatal(
        'FORECR_CARRIER_BOARD_TYPE "%s" is not known. Valid values: %s, or %s for '
        "a build without a FORECR carrier board."
        % (board, ", ".join(known_boards), _NO_BOARD)
    )


def _module_name(machine, alias):
    """Return the module part of the device tree name for a machine."""
    # Machines that do not follow the naming scheme (for example
    # "jetson-agx-orin-devkit") are listed in FORECR_DTB_MODULE_ALIAS.
    if alias:
        return alias

    # Regular machine: "p3737-0000-p3701-0004" -> "p3737-0000+p3701-0004".
    match = _MACHINE_NAME.fullmatch(machine)
    if match:
        return "%s+%s" % match.groups()

    bb.fatal(
        'conf/forecr-config.inc: cannot derive the device tree name from MACHINE "%s" '
        "(expected pXXXX-XXXX-pXXXX-XXXX or a machine listed in "
        "FORECR_DTB_MODULE_ALIAS). Set KERNEL_DEVICETREE manually instead." % machine
    )


def _board_part(board, part, known_boards):
    """Return the board part of the device tree name, e.g. "dsboard-agx-base"."""
    if part:
        return part

    # "JETSON" is a valid value (no FORECR board), but it cannot be combined
    # with the automatic device tree selection of conf/forecr-config.inc.
    if board == _NO_BOARD:
        bb.fatal(
            'conf/forecr-config.inc: FORECR_CARRIER_BOARD_TYPE is "%s" (no FORECR '
            'carrier board), so there is nothing to select. Remove "require '
            'conf/forecr-config.inc" from local.conf for a stock NVIDIA build, or '
            "select one of: %s" % (board, ", ".join(known_boards))
        )

    # Two different mistakes, two different messages.
    if not board:
        problem = "is not set"
    else:
        problem = '"%s" is not known' % board

    bb.fatal(
        "conf/forecr-config.inc: FORECR_CARRIER_BOARD_TYPE %s. Valid values: %s"
        % (problem, ", ".join(known_boards))
    )


def _check_super(use_super, machine, module):
    """Stop if FORECR_DTB_SUPER is set for a module without "-nv-super" device trees."""
    if not use_super:
        return

    # Only the Orin NX / Orin Nano modules (p3767) have "-nv-super" device trees.
    module_type = module.split("+")[-1]
    if module_type.startswith("p3767"):
        return

    bb.fatal(
        'conf/forecr-config.inc: FORECR_DTB_SUPER = "1" is only available for '
        'Orin NX / Orin Nano modules (p3767), but MACHINE "%s" is another module '
        "family." % machine
    )


def _check_module_family(board, family, machine, module):
    """Stop if the carrier board cannot be used with the module of MACHINE.

    family is "p3701" (Jetson AGX Orin) or "p3767" (Jetson Orin NX / Nano), as
    recorded in FORECR_BOARD_SOM. The module part of the device tree name,
    e.g. "p3737-0000+p3701-0004", ends with the module type.
    """
    # A board that is missing from the FORECR_BOARD_SOM table is a mistake in
    # conf/forecr-boards.inc, not in the user's configuration.
    if not family:
        bb.fatal(
            'conf/forecr-boards.inc: FORECR_CARRIER_BOARD_TYPE "%s" has no '
            "FORECR_BOARD_SOM entry" % board
        )

    module_type = module.split("+")[-1]
    if module_type.startswith(family):
        return

    bb.fatal(
        'conf/forecr-config.inc: FORECR_CARRIER_BOARD_TYPE "%s" is designed for %s '
        'modules, but MACHINE "%s" is a different module family '
        "(p3701 = AGX Orin, p3767 = Orin NX/Nano)." % (board, family, machine)
    )


def _append_words(words):
    """Return the words as text to append to a variable: empty for no words.

    The leading space keeps the words apart from the existing value. Returning
    nothing (and not a lone space) leaves the variable exactly as it was when no
    feature is selected, so nothing is rebuilt for such a configuration.
    """
    return "".join(" " + word for word in words)


def _unique(items):
    """Return the items without duplicates, in their original order."""
    result = []
    for item in items:
        if item not in result:
            result.append(item)
    return result


def _ai_features(selected, known, implies, strict):
    """Return the selected features and everything they imply, in install order.

    Implied features come first, so "docker" gives cuda, cudnn, tensorrt, docker.
    A feature name that does not exist stops the parsing with an explanatory
    error when strict is true, and is skipped otherwise.
    """
    wanted = []
    for feature in (selected or "").split():
        if feature in known:
            wanted.append(feature)
        elif strict:
            bb.fatal(
                'conf/forecr-ai.inc: FORECR_AI_FEATURES contains "%s", which is not '
                "known. Valid values (separated by spaces): %s"
                % (feature, ", ".join(known))
            )

    result = []

    def add(feature):
        # A feature is added after the features it implies. A feature that is
        # already in the result is skipped, which also ends any loop.
        if feature in result:
            return
        result.append(feature)  # marks it as visited
        for other in (implies.get(feature) or "").split():
            if other not in known:
                if strict:
                    bb.fatal(
                        'conf/forecr-ai.inc: FORECR_AI_IMPLIES[%s] names "%s", which '
                        "is not a feature." % (feature, other)
                    )
                continue
            add(other)
        # Move behind its implied features.
        result.remove(feature)
        result.append(feature)

    for feature in wanted:
        add(feature)
    return result
