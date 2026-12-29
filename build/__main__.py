# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""python -m build WHAT [--version 1.0.2] [--out DIR]
  firmware   out/AnalogRefactored_VERSION.bin, for the editor's page Firmware
  loader     out/loader/: the boot loader, its rescue programs
  editor     out/AnalogRefactored editor.html (needs loader and firmware data; builds the catalog)
  plugin     out/plugin/ (docs/PLUGIN.md says what it needs)
  docs       docs/EFFECTS.md from data/, the contracts' pages
  circuits   writes firmware/circuits/gen/*.c anew from specs/*.py
  check      builds nothing for the pedal; are all files there, does the circuits' code belong to their descriptions?"""
import argparse, glob, hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from . import tools


def circuits(only_look=False):
    k = os.path.join(tools.FW, "circuits"); names = sorted(os.path.splitext(os.path.basename(f))[0] for f in glob.glob(k + "/specs/*.py")); rd = lambda n: open(f"{k}/gen/{n}.c", encoding="utf-8").read(); old = {n: rd(n) for n in names}
    with ThreadPoolExecutor(os.cpu_count()) as x: list(x.map(lambda n: tools.run(sys.executable, k + "/kit.py", "gen", n, stdout=subprocess.DEVNULL), names))
    bad = [n for n in names if rd(n) != old[n]]
    if only_look: [open(f"{k}/gen/{n}.c", "w", encoding="utf-8").write(old[n]) for n in bad]
    print(f"{len(names)} circuits, " + (f"{len(bad)} {'differ from their description' if only_look else 'changed'}: {bad}" if bad else "the code of each belongs to its description")); return bad


def main():
    a = argparse.ArgumentParser(prog="python -m build", description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter); a.add_argument("what", choices="firmware loader editor plugin docs circuits check".split()); a.add_argument("--version", default=open(os.path.join(tools.ROOT, "VERSION")).read().strip()); a.add_argument("--out", default=tools.OUT); a.add_argument("--no-boot", action="store_true", help="a firmware that cannot write a boot loader"); a = a.parse_args(); os.makedirs(a.out, exist_ok=True)
    if a.what == "firmware":
        from . import image; f = image.make(a.version, a.out, not a.no_boot); print(f, os.path.getsize(f), "bytes\nsha256", hashlib.sha256(open(f, "rb").read()).hexdigest())
    if a.what == "loader": tools.run(sys.executable, os.path.join(tools.FW, "loader", "build.py"), os.path.join(a.out, "loader"))
    if a.what == "editor": from . import editor; editor.make(os.path.join(a.out, "AnalogRefactored editor.html"))
    if a.what == "plugin": tools.run(sys.executable, os.path.join(tools.ROOT, "plugin", "build.py"), "fx"); tools.run(sys.executable, os.path.join(tools.ROOT, "plugin", "build.py"), "bundle")
    if a.what == "docs": from . import docs; docs.write(); tools.run(sys.executable, os.path.join(tools.FW, "contracts", "contracts.py"), "docs")
    if a.what in ("circuits", "check"): bad = circuits(a.what == "check"); sys.exit(a.what == "check" and bool(bad) + bool(subprocess.run([sys.executable, os.path.join(tools.FW, "contracts", "contracts.py"), "check"]).returncode) > 0)


if __name__ == "__main__": main()
