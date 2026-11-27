#!/usr/bin/env python3

"""End-to-end tests for the OpenBSD PF vendor import."""

import importlib.util
from pathlib import Path
import subprocess
import tempfile
import unittest


TOOL = Path(__file__).resolve().parents[1] / "pf_vendor.py"
spec = importlib.util.spec_from_file_location("pf_vendor", TOOL)
pf_vendor = importlib.util.module_from_spec(spec)
spec.loader.exec_module(pf_vendor)


def git(repo, *args):
    return subprocess.check_output(["git", "-C", str(repo), *args], text=True).strip()


class VendorImportTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.source = self.root / "openbsd"
        self.source.mkdir()
        git(self.source, "init", "-q")
        git(self.source, "config", "user.email", "pf-test@example.invalid")
        git(self.source, "config", "user.name", "PF test")
        git(self.source, "remote", "add", "origin", "https://github.com/openbsd/src.git")
        self.vendor = self.root / "vendor"
        self.selection = ("sys/net/pf.c", "sbin/pfctl")

    def commit(self, kernel=b"kernel v1\n", parser=b"parser v1\n"):
        kernel_path = self.source / "sys/net/pf.c"
        parser_path = self.source / "sbin/pfctl/parse.y"
        kernel_path.parent.mkdir(parents=True, exist_ok=True)
        parser_path.parent.mkdir(parents=True, exist_ok=True)
        kernel_path.write_bytes(kernel)
        parser_path.write_bytes(parser)
        git(self.source, "add", ".")
        git(self.source, "commit", "-qm", "PF fixture")
        return git(self.source, "rev-parse", "HEAD")

    def test_import_and_verify_preserve_upstream_bytes(self):
        revision = self.commit()
        pf_vendor.import_source(self.source, revision, self.vendor, self.selection)

        self.assertEqual((self.vendor / "src/sys/net/pf.c").read_bytes(), b"kernel v1\n")
        self.assertEqual((self.vendor / "src/sbin/pfctl/parse.y").read_bytes(), b"parser v1\n")
        self.assertEqual(pf_vendor.verify(self.vendor), 2)

    def test_unknown_revision_does_not_create_vendor_tree(self):
        self.commit()
        with self.assertRaises(ValueError):
            pf_vendor.import_source(self.source, "0" * 40, self.vendor, self.selection)
        self.assertFalse(self.vendor.exists())

    def test_different_origin_is_rejected(self):
        revision = self.commit()
        git(self.source, "remote", "set-url", "origin", "https://github.com/example/not-openbsd.git")
        with self.assertRaises(ValueError):
            pf_vendor.import_source(self.source, revision, self.vendor, self.selection)
        self.assertFalse(self.vendor.exists())

    def test_changed_source_checkout_is_rejected(self):
        revision = self.commit()
        (self.source / "sys/net/pf.c").write_bytes(b"uncommitted edit\n")
        with self.assertRaises(ValueError):
            pf_vendor.import_source(self.source, revision, self.vendor, self.selection)
        self.assertFalse(self.vendor.exists())

    def test_hidden_source_edit_is_rejected_by_blob_hash(self):
        revision = self.commit()
        git(self.source, "update-index", "--assume-unchanged", "sys/net/pf.c")
        (self.source / "sys/net/pf.c").write_bytes(b"hidden edit\n")
        self.assertEqual(git(self.source, "status", "--porcelain"), "")

        with self.assertRaises(ValueError):
            pf_vendor.import_source(self.source, revision, self.vendor, self.selection)
        self.assertFalse(self.vendor.exists())

    def test_revision_must_be_checked_out(self):
        old_revision = self.commit()
        self.commit(kernel=b"kernel v2\n")
        with self.assertRaises(ValueError):
            pf_vendor.import_source(self.source, old_revision, self.vendor, self.selection)
        self.assertFalse(self.vendor.exists())

    def test_modified_vendor_tree_blocks_update(self):
        old_revision = self.commit()
        pf_vendor.import_source(self.source, old_revision, self.vendor, self.selection)
        (self.vendor / "src/sys/net/pf.c").write_bytes(b"local change\n")
        new_revision = self.commit(kernel=b"kernel v2\n")

        with self.assertRaises(ValueError):
            pf_vendor.import_source(self.source, new_revision, self.vendor, self.selection)
        self.assertEqual((self.vendor / "src/sys/net/pf.c").read_bytes(), b"local change\n")

    def test_symlink_in_upstream_selection_is_rejected(self):
        self.commit()
        link = self.source / "sbin/pfctl/escape"
        link.symlink_to("../../../../outside")
        git(self.source, "add", ".")
        git(self.source, "commit", "-qm", "Add unsafe link")
        revision = git(self.source, "rev-parse", "HEAD")

        with self.assertRaises(ValueError):
            pf_vendor.import_source(self.source, revision, self.vendor, self.selection)
        self.assertFalse(self.vendor.exists())


if __name__ == "__main__":
    unittest.main()
