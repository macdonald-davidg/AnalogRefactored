# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""where the compilers are"""
import os, shutil, subprocess
ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")); FW = os.path.join(ROOT, "firmware"); OUT = os.path.join(ROOT, "out")
SOUND = os.environ.get("SOUND", os.path.join(ROOT, "sound"))          # another folder with voices, cabinets, captures: docs/SOUND.md


def arm(name):
    """a tool of the Arm GNU toolchain (arm-none-eabi, 14.2): from the folder ARM_TOOLCHAIN, or from the PATH"""
    d = os.environ.get("ARM_TOOLCHAIN"); p = os.path.join(d, "arm-none-eabi-" + name) if d else shutil.which("arm-none-eabi-" + name)
    if not p or not os.path.exists(p): raise SystemExit("The Arm GNU toolchain (arm-none-eabi) is missing. Install version 14.2 and set ARM_TOOLCHAIN to its bin folder: docs/BUILDING.md")
    return p


def run(*a, **k): return subprocess.run([str(x) for x in a], check=True, **k)


def symbols(elf):
    """name -> address"""
    return {p[2]: int(p[0], 16) for p in (l.split() for l in run(arm("nm"), elf, capture_output=True, text=True).stdout.splitlines()) if len(p) == 3}


def cut(elf, *sections):
    """the bytes of some sections"""
    o = elf + ".cut"; run(arm("objcopy"), "-O", "binary", *[x for s in sections for x in ("-j", s)], elf, o); return open(o, "rb").read()
