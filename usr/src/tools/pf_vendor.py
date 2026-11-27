#!/usr/bin/env python3
"""Import an explicit OpenBSD PF Git revision without editing upstream files."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import uuid


SOURCE_URL = "https://github.com/openbsd/src"
SELECTION_FILE = Path(__file__).with_name("pf-vendor-paths.txt")
DEFAULT_VENDOR = Path(__file__).resolve().parents[1] / "contrib/openbsd-pf"


def _git(source, *args):
    result = subprocess.run(
        ["git", "-C", str(source), *args],
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
    )
    if result.returncode:
        raise ValueError(result.stderr.decode(errors="replace").strip())
    return result.stdout


def _safe_path(name):
    path = Path(name)
    if path.is_absolute() or not name or any(part in ("", ".", "..") for part in path.parts):
        raise ValueError("unsafe source path: " + name)
    return name


def _selection_from_file():
    return tuple(
        _safe_path(line.strip())
        for line in SELECTION_FILE.read_text().splitlines()
        if line.strip() and not line.lstrip().startswith("#")
    )


def _source_files(source, revision, selection):
    if not re.fullmatch(r"[0-9a-f]{40}", revision):
        raise ValueError("revision must be a full Git commit SHA-1")
    resolved = _git(source, "rev-parse", "--verify", revision + "^{commit}").decode().strip()
    if resolved != revision:
        raise ValueError("revision does not identify the requested commit")
    if _git(source, "rev-parse", "HEAD").decode().strip() != revision:
        raise ValueError("requested revision is not checked out")
    for path in selection:
        _safe_path(path)
    if _git(source, "status", "--porcelain", "--untracked-files=no", "--", *selection):
        raise ValueError("selected upstream files have local changes")
    records = _git(source, "ls-tree", "-r", "-z", revision, "--", *selection)
    files = {}
    for record in records.split(b"\0"):
        if not record:
            continue
        metadata, raw_path = record.split(b"\t", 1)
        mode, kind, object_id = metadata.split(b" ")
        path = _safe_path(raw_path.decode("utf-8"))
        if mode not in (b"100644", b"100755") or kind != b"blob":
            raise ValueError("non-regular upstream file: " + path)
        files[path] = (mode, object_id.decode("ascii"))
    for selected in selection:
        if not any(path == selected or path.startswith(selected + "/") for path in files):
            raise ValueError("upstream selection is missing: " + selected)
    return files


def verify(vendor):
    """Return the file count, or reject a dirty or incomplete vendor tree."""
    vendor = Path(vendor)
    manifest_path = vendor / "UPSTREAM.json"
    if not manifest_path.is_file():
        raise ValueError("vendor manifest is missing")
    manifest = json.loads(manifest_path.read_text())
    expected = manifest.get("files")
    if not isinstance(expected, dict):
        raise ValueError("invalid vendor manifest")
    source = vendor / "src"
    actual = set()
    for path in source.rglob("*"):
        if path.is_symlink():
            raise ValueError("symlink in vendor tree: " + str(path))
        if path.is_file():
            actual.add(str(path.relative_to(source)))
    if actual != set(expected):
        raise ValueError("vendor file list differs from UPSTREAM.json")
    for name, digest in expected.items():
        _safe_path(name)
        value = hashlib.sha256((source / name).read_bytes()).hexdigest()
        if value != digest:
            raise ValueError("vendor file differs from upstream: " + name)
    return len(expected)


def import_source(source, revision, vendor=DEFAULT_VENDOR, selection=None):
    """Import selected files from a local GitHub mirror checkout at revision."""
    source, vendor = Path(source), Path(vendor)
    origin = _git(source, "remote", "get-url", "origin").decode().strip()
    if origin not in (
        SOURCE_URL,
        SOURCE_URL + ".git",
        "git@github.com:openbsd/src.git",
        "ssh://git@github.com/openbsd/src.git",
    ):
        raise ValueError("source origin is not the OpenBSD GitHub mirror")
    selection = tuple(selection) if selection is not None else _selection_from_file()
    files = _source_files(source, revision, selection)
    if vendor.exists():
        verify(vendor)
    vendor.parent.mkdir(parents=True, exist_ok=True)
    stage = Path(tempfile.mkdtemp(prefix=".openbsd-pf-stage-", dir=vendor.parent))
    try:
        hashes = {}
        for name, (mode, object_id) in sorted(files.items()):
            input_path = source / name
            if not input_path.is_file() or input_path.is_symlink():
                raise ValueError("selected upstream file is missing: " + name)
            data = input_path.read_bytes()
            git_blob = b"blob " + str(len(data)).encode("ascii") + b"\0" + data
            if hashlib.sha1(git_blob).hexdigest() != object_id:
                raise ValueError("selected upstream file differs from Git: " + name)
            output = stage / "src" / name
            output.parent.mkdir(parents=True, exist_ok=True)
            output.write_bytes(data)
            output.chmod(0o755 if mode == b"100755" else 0o644)
            hashes[name] = hashlib.sha256(data).hexdigest()
        manifest = {"source": SOURCE_URL, "revision": revision, "files": hashes}
        (stage / "UPSTREAM.json").write_text(json.dumps(manifest, sort_keys=True, indent=2) + "\n")
        verify(stage)
        if vendor.exists():
            backup = vendor.parent / (".openbsd-pf-backup-" + uuid.uuid4().hex)
            os.rename(vendor, backup)
            try:
                os.rename(stage, vendor)
            except OSError:
                os.rename(backup, vendor)
                raise
            shutil.rmtree(backup)
        else:
            os.rename(stage, vendor)
    finally:
        if stage.exists():
            shutil.rmtree(stage)
    return len(files)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    importer = commands.add_parser("import", help="import an explicit upstream Git revision")
    importer.add_argument("--source", required=True, type=Path, help="OpenBSD GitHub checkout")
    importer.add_argument("--revision", required=True, help="full upstream Git commit SHA-1")
    importer.add_argument("--destination", type=Path, default=DEFAULT_VENDOR)
    checker = commands.add_parser("verify", help="check imported files against UPSTREAM.json")
    checker.add_argument("--destination", type=Path, default=DEFAULT_VENDOR)
    args = parser.parse_args(argv)
    try:
        count = (import_source(args.source, args.revision, args.destination)
                 if args.command == "import" else verify(args.destination))
    except (ValueError, OSError, subprocess.CalledProcessError) as error:
        parser.exit(1, "pf_vendor: " + str(error) + "\n")
    print("verified" if args.command == "verify" else "imported", count, "OpenBSD PF files")
    return 0


if __name__ == "__main__":
    sys.exit(main())
