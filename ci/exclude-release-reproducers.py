#!/usr/bin/env python3
"""Remove reproducer inputs from the extracted, disposable Release source."""
from pathlib import Path
import sys

root = Path(sys.argv[1]).resolve()
if (root / ".git").exists() or not (root / "runtest/cve").is_file():
    sys.exit("expected an extracted LTP source archive")

excluded = set((root / "ci/svm-release-excluded-binaries").read_text().splitlines())
catalog = (line.split() for line in (root / "runtest/cve").read_text().splitlines())
excluded.update(row[1] for row in catalog if row and not row[0].startswith("#"))
for path in (root / "testcases").rglob("*"):
    if not path.is_file():
        continue
    if path.name in excluded or path.stem in excluded:
        path.unlink()
