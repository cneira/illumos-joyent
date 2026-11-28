#!/usr/bin/env python3
"""Check that local PF changes are reproducible and reject upstream drift."""

import importlib.util
import json
import hashlib
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


TOOLS = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(TOOLS))
spec = importlib.util.spec_from_file_location("pf_stage", TOOLS / "pf_stage.py")
pf_stage = importlib.util.module_from_spec(spec)
spec.loader.exec_module(pf_stage)


class StageTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.vendor = self.root / "vendor"
        source = self.vendor / "src/net"
        source.mkdir(parents=True)
        (source / "pfvar.h").write_text("old ioctl\n")
        digest = hashlib.sha256(b"old ioctl\n").hexdigest()
        (self.vendor / "UPSTREAM.json").write_text(json.dumps({"files": {"net/pfvar.h": digest}}))
        self.patches = self.root / "patches"
        self.patches.mkdir()
        (self.patches / "001-test.patch").write_text(
            "diff --git a/net/pfvar.h b/net/pfvar.h\n"
            "--- a/net/pfvar.h\n+++ b/net/pfvar.h\n"
            "@@ -1 +1 @@\n-old ioctl\n+PF ioctl\n"
        )
        self.output = self.root / "staged"

    def test_stage_applies_patch_without_editing_vendor(self):
        self.assertEqual(pf_stage.stage(self.vendor, self.patches, self.output), 1)
        self.assertEqual((self.output / "net/pfvar.h").read_text(), "PF ioctl\n")
        self.assertEqual((self.vendor / "src/net/pfvar.h").read_text(), "old ioctl\n")

    def test_patch_drift_fails_without_partial_output(self):
        (self.patches / "001-test.patch").write_text(
            "diff --git a/net/pfvar.h b/net/pfvar.h\n"
            "--- a/net/pfvar.h\n+++ b/net/pfvar.h\n"
            "@@ -1 +1 @@\n-other ioctl\n+PF ioctl\n"
        )
        with self.assertRaisesRegex(ValueError, "does not apply"):
            pf_stage.stage(self.vendor, self.patches, self.output)
        self.assertFalse(self.output.exists())

    def test_stage_inside_an_existing_git_checkout(self):
        subprocess.run(["git", "init", "-q", str(self.root)], check=True)
        self.output = self.root / "build/staged"
        pf_stage.stage(self.vendor, self.patches, self.output)
        self.assertEqual((self.output / "net/pfvar.h").read_text(), "PF ioctl\n")
        self.assertEqual((self.vendor / "src/net/pfvar.h").read_text(), "old ioctl\n")

    def test_modified_vendor_is_rejected(self):
        (self.vendor / "src/net/pfvar.h").write_text("modified\n")
        with self.assertRaisesRegex(ValueError, "differs from upstream"):
            pf_stage.stage(self.vendor, self.patches, self.output)
        self.assertFalse(self.output.exists())


if __name__ == "__main__":
    unittest.main()
