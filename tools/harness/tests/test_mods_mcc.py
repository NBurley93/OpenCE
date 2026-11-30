"""The groups of the mods' tags played over a map as its tags load (mods.c): all of them on an Xbox or Custom Edition
map, only sounds on an MCC map, and all of them again on the next map that is not one."""

import re
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import CHECK_FAILED, build, function, mutated, read, run  # noqa: E402

CASES = ["stock", "mcc", "mcc-then-stock"]

FUNCTIONS = ["mods_update", "mods_let_go", "mods_tags_loaded"]

# a fault in the code, the function it is in, and the case that must catch it
NEGATIVE_CONTROLS = {
    "plays-bitmaps-on-mcc": (("\tif (!mods_globals.mcc)\n\t{\n\t\tmods_globals.string_count",
                              "\tif (1)\n\t{\n\t\tmods_globals.string_count"), "mods_update", "mcc"),
    "plays-models-on-mcc": (("\tif (!mods_globals.mcc)\n\t{\n\t\tmods_globals.model_count",
                             "\tif (1)\n\t{\n\t\tmods_globals.model_count"), "mods_update", "mcc"),
    "mods-off-on-mcc": (("\tmods_globals.map_loaded = TRUE;",
                         "\tif (mcc_level_name(map_name))\n\t\treturn;\n\tmods_globals.map_loaded = TRUE;"),
                        "mods_tags_loaded", "mcc"),
    "mcc-never-said": (("\tmods_globals.mcc = map_name && mcc_level_name(map_name);", ""),
                       "mods_tags_loaded", "mcc"),
}


def mods_globals(source):
    """mods.c's anonymous `static struct { ... } mods_globals;`"""
    match = re.search(r"^static struct\s*\{.*?^\} mods_globals;", source, re.M | re.S)
    if not match:
        raise LookupError("mods_globals not found in mods.c")
    return match.group(0)


def generated(fault=None, faulty_function=None):
    source = read("port/linux/game/mods.c")
    text = mods_globals(source) + "\n\nstatic void mods_let_go(boolean give_back);\n\n"
    for name in FUNCTIONS:
        code = function(source, name)
        if fault and name == faulty_function:
            code = mutated(code, *fault)
        text += code + "\n"
    return (("under_test.inc", text),)


@pytest.mark.parametrize("case", CASES)
def test_case(case):
    status, output = run(build("mods_mcc", generated()), case)
    assert status == 0, output


@pytest.mark.parametrize("control", NEGATIVE_CONTROLS)
def test_negative_control(control):
    fault, faulty_function, case = NEGATIVE_CONTROLS[control]
    status, output = run(build("mods_mcc", generated(fault, faulty_function)), case)
    assert status == CHECK_FAILED, f"the code with a fault ({control}) passed '{case}': the test cannot see it"
