#!/usr/bin/env python3
"""Stage a verified OpenBSD PF snapshot with illumos-specific patches."""

import argparse
from pathlib import Path
import shutil
import subprocess
import tempfile

from pf_vendor import verify


DEFAULT_VENDOR = Path(__file__).resolve().parents[1] / "contrib/openbsd-pf"
DEFAULT_PATCHES = Path(__file__).resolve().parents[1] / "common/pf/patches"


def stage(vendor, patches, output):
    vendor, patches, output = Path(vendor), Path(patches), Path(output)
    verify(vendor)
    if output.exists():
        raise ValueError("stage output already exists: " + str(output))
    if not patches.is_dir():
        raise ValueError("PF patch directory is missing: " + str(patches))
    output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix=".pf-stage-", dir=output.parent) as temp:
        work = Path(temp) / "src"
        shutil.copytree(vendor / "src", work)
        # `git apply` otherwise discovers a parent Joyent checkout and can
        # report success while writing outside the staged tree.
        subprocess.run(["git", "-C", str(work), "init", "-q"], check=True)
        for patch in sorted(patches.glob("*.patch")):
            result = subprocess.run(
                ["git", "-C", str(work), "apply", "--check", str(patch)],
                capture_output=True, text=True,
            )
            if result.returncode:
                raise ValueError(f"PF patch {patch.name} does not apply: {result.stderr.strip()}")
            subprocess.run(["git", "-C", str(work), "apply", str(patch)], check=True)
        shutil.rmtree(work / ".git")
        work.rename(output)
    return len(list(patches.glob("*.patch")))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--vendor", type=Path, default=DEFAULT_VENDOR)
    parser.add_argument("--patches", type=Path, default=DEFAULT_PATCHES)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    count = stage(args.vendor, args.patches, args.output)
    print(f"staged OpenBSD PF with {count} illumos patches at {args.output}")


if __name__ == "__main__":
    main()
