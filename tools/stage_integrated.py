#!/usr/bin/env python3
"""Stages everything except implementer work in progress: files under src/wip/<letter>/ that are not delinks units,
and headers under include/wip/<letter>/ that no unit includes."""
import re, subprocess
from pathlib import Path
ROOT = Path(__file__).parent.parent
subprocess.run(["git", "add", "-A"], cwd=ROOT, check=True)
delinks = (ROOT / "config/eur/arm9/delinks.txt").read_text()
units = set(re.findall(r"^(src/\S+):$", delinks, re.M))
included = set()
for u in units:
    p = ROOT / u
    if p.exists():
        included |= set(re.findall(r'#include "([^"]+)"', p.read_text()))
staged = subprocess.run(["git", "diff", "--cached", "--name-only", "--diff-filter=A"], cwd=ROOT, capture_output=True, text=True).stdout.split()
drop = []
for f in staged:
    # src/gba/portable is the source of the portable build (docs/portable.md), not of a delinks unit
    if f.startswith("src/") and not f.startswith("src/gba/portable/") and f.endswith((".c", ".cpp")) and f not in units:
        drop.append(f)
    m = re.match(r"include/(wip/[A-Z0-9]+/.+)", f)
    if m and m.group(1) not in included:
        drop.append(f)
    # Stray tool output (object files, files new at the repository root) is never part of an integration commit.
    if f.endswith((".o", ".obj")) or "/" not in f:
        drop.append(f)
if drop:
    subprocess.run(["git", "reset", "-q", "--", *drop], cwd=ROOT, check=True)
    print(f"left {len(drop)} work-in-progress files unstaged")
