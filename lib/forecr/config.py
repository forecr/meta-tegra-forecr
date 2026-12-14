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
    conf/forecr-boards.inc. Without a known FORECR board (for example the
    "JETSON" default) the standard "defconfig" is used.
    """
    board = d.getVar("FORECR_CARRIER_BOARD_TYPE")
    board_known = bool(board) and d.getVarFlag("FORECR_DTB_BOARD", board) is not None
    defconfig = d.getVarFlag("FORECR_KBUILD_DEFCONFIG", board) if board else None

    if defconfig:
        return defconfig

    # A known board without a defconfig is a mistake in conf/forecr-boards.inc.
    # Falling back to "defconfig" here would silently build the wrong kernel.
    if board_known:
        bb.fatal(
            'conf/forecr-boards.inc: FORECR_CARRIER_BOARD_TYPE "%s" has no '
            "FORECR_KBUILD_DEFCONFIG entry" % board
        )

    return "defconfig"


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

    # Two different mistakes, two different messages.
    if not board:
        problem = "is not set"
    else:
        problem = '"%s" is not known' % board

    bb.fatal(
        "conf/forecr-config.inc: FORECR_CARRIER_BOARD_TYPE %s. Valid values: %s"
        % (problem, ", ".join(known_boards))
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
