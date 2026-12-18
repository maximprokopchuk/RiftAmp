#!/usr/bin/env python3
"""Check published RIFT releases on demand. Never install or execute downloads."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import platform
import re
import secrets
import stat
import subprocess
import sys
import tempfile

REPO = "maximprokopchuk/RiftAmp"
API = f"repos/{REPO}/releases"
WEB = f"https://github.com/{REPO}/releases"
SUMS = "SHA256SUMS.txt"
PACKAGES = {
    "macos": "macOS.pkg",
    "windows": "Windows-x64.exe",
    "deb": "Linux-amd64.deb",
    "rpm": "Linux-x86_64.rpm",
    "tar": "Linux-x86_64.tar.gz",
}
NUMBER = r"(0|[1-9][0-9]{0,8})"
VERSION = re.compile(r"v?" + r"\.".join([NUMBER] * 3) + r"(?:-beta\." + NUMBER + r")?")


class UpdateError(Exception):
    pass


def version(text):
    """RIFT tag order, e.g. beta.2 < beta.10 < stable < next patch beta."""
    m = VERSION.fullmatch(text) if isinstance(text, str) else None
    if not m:
        raise UpdateError("Expected X.Y.Z or X.Y.Z-beta.N, optionally prefixed with v.")
    major, minor, patch, beta = m.groups()
    return int(major), int(minor), int(patch), beta is None, int(beta or 0)


def github(endpoint, limit, binary=False):
    # gh handles its own login, including redirects for private release assets.
    # Never use a URL from a response, run a shell, or echo authenticated errors.
    cmd = ["gh", "api", "--hostname", "github.com", "--method", "GET", endpoint]
    if binary:
        cmd.extend(["--header", "Accept: application/octet-stream"])
    with tempfile.TemporaryFile() as stream:
        try:
            subprocess.run(cmd, check=True, stdout=stream, stderr=subprocess.DEVNULL,
                           stdin=subprocess.DEVNULL, timeout=300 if binary else 30)
        except (OSError, subprocess.SubprocessError) as exc:
            raise UpdateError("GitHub request failed. Check gh auth status, repository access and connectivity.") from exc
        if stream.tell() > limit:
            raise UpdateError("GitHub response exceeds the allowed size.")
        stream.seek(0)
        return stream.read(limit + 1)


def latest(include_beta):
    best = None
    page = 1
    while True:
        data = json.loads(github(f"{API}?per_page=100&page={page}", 16 << 20))
        if not isinstance(data, list) or len(data) > 100:
            raise UpdateError("Invalid GitHub release list.")
        for release in data:
            if not isinstance(release, dict) or release.get("draft") is not False:
                continue
            tag = release.get("tag_name")
            if not isinstance(tag, str) or not tag.startswith("v") or not VERSION.fullmatch(tag):
                continue
            key = version(tag)
            beta = not key[3]
            if release.get("prerelease") is not beta or (beta and not include_beta):
                continue
            if best is None or key > best[0]:
                best = key, release
        if len(data) < 100:
            return best
        page += 1


def package_name(tag, target):
    major, minor, patch, _, _ = version(tag)
    return f"RIFT-{major}.{minor}.{patch}-{PACKAGES[target]}"


def target_for_host():
    system, arch = platform.system(), platform.machine().lower()
    if system == "Darwin" and arch in ("arm64", "x86_64"):
        return "macos"
    if arch in ("amd64", "x86_64"):
        if system == "Windows":
            return "windows"
        if system == "Linux":
            return "tar"
    raise UpdateError("No matching installer. Specify --platform to download for another computer.")


def asset(release, name):
    assets = release.get("assets")
    if not isinstance(assets, list):
        raise UpdateError("Invalid release assets.")
    matches = [a for a in assets if isinstance(a, dict) and a.get("name") == name]
    if len(matches) != 1 or matches[0].get("state") != "uploaded":
        raise UpdateError(f"Expected one uploaded asset named {name}.")
    info = matches[0]
    asset_id, size = info.get("id"), info.get("size")
    limit = 65536 if name == SUMS else 256 << 20
    if type(asset_id) is not int or asset_id <= 0 or type(size) is not int or not 0 < size <= limit:
        raise UpdateError(f"Invalid asset ID or size for {name}.")
    body = github(f"{API}/assets/{asset_id}", size, binary=True)
    if len(body) != size:
        raise UpdateError(f"Incorrect size for {name}.")
    digest = info.get("digest")
    if digest is not None and digest != "sha256:" + hashlib.sha256(body).hexdigest():
        raise UpdateError(f"GitHub digest mismatch for {name}.")
    return body


def checksum(manifest, name):
    entries = {}
    for line in manifest.decode("ascii").splitlines():
        match = re.fullmatch(r"([a-fA-F0-9]{64}) [ *]([a-zA-Z0-9_][a-zA-Z0-9_.-]*)", line)
        if not match or match[2] in entries:
            raise UpdateError("Malformed or duplicate SHA256SUMS.txt entry.")
        entries[match[2]] = match[1].lower()
    if name not in entries:
        raise UpdateError(f"Missing SHA-256 for {name}.")
    return entries[name]


def open_folder(folder):
    # Pin every POSIX directory component so a subsequent rename cannot redirect
    # a write. Windows directory links include junctions and reparse points.
    if ".." in folder.parts:
        raise UpdateError("Choose a directory without '..' components.")
    if os.name == "nt":
        for path in [*reversed(folder.parents), folder]:
            st = path.lstat()
            if st.st_file_attributes & stat.FILE_ATTRIBUTE_REPARSE_POINT or not stat.S_ISDIR(st.st_mode):
                raise UpdateError("Choose a plain directory without links or junctions.")
        return None
    flags = os.O_DIRECTORY | os.O_RDONLY | os.O_NOFOLLOW
    fd = os.open(folder.anchor, flags)
    try:
        for part in folder.parts[1:]:
            child = os.open(part, flags, dir_fd=fd)
            os.close(fd)
            fd = child
        return fd
    except BaseException:
        os.close(fd)
        raise


def download(release, target, folder):
    name = package_name(release["tag_name"], target)
    folder = folder.expanduser().absolute()
    fd = open_folder(folder)
    dest = name if fd is not None else folder / name
    try:
        try:
            os.stat(dest, dir_fd=fd, follow_symlinks=False)
        except FileNotFoundError:
            pass
        else:
            raise UpdateError(f"Refusing to overwrite {name}.")
        expected = checksum(asset(release, SUMS), name)
        body = asset(release, name)
        if hashlib.sha256(body).hexdigest() != expected:
            raise UpdateError(f"SHA256SUMS.txt mismatch for {name}.")

        # An interrupted transfer or partial write must never appear under the
        # installer name. Both publish operations fail if a new path appeared.
        temp = ".rift-" + secrets.token_hex(16) + ".part"
        if fd is None:
            temp = folder / temp
        flags = os.O_WRONLY | os.O_CREAT | os.O_EXCL | getattr(os, "O_BINARY", 0)
        handle = os.open(temp, flags, 0o600, dir_fd=fd)
        try:
            with os.fdopen(handle, "wb") as stream:
                stream.write(body)
                stream.flush()
                os.fsync(stream.fileno())
            if fd is None:
                os.rename(temp, dest)  # Windows rename refuses existing files
                temp = None
            else:
                os.link(temp, dest, src_dir_fd=fd, dst_dir_fd=fd, follow_symlinks=False)
        finally:
            if temp is not None:
                os.unlink(temp, dir_fd=fd)
    finally:
        if fd is not None:
            os.close(fd)
    return folder / name, expected


def main(args=None):
    parser = argparse.ArgumentParser(description=__doc__, allow_abbrev=False)
    parser.add_argument("--current", help="installed tag, e.g. v0.15.0-beta.1")
    parser.add_argument("--beta", action="store_true", help="include published beta releases")
    parser.add_argument("--platform", choices=PACKAGES, help="override platform (Linux defaults to tar)")
    parser.add_argument("--download", nargs="?", const=Path("."), type=Path, metavar="DIRECTORY",
                        help="save a verified upgrade in an existing folder (default: current folder)")
    opts = parser.parse_args(args)
    if opts.download is not None and not opts.current:
        parser.error("--download requires --current to prevent accidental downgrades")
    try:
        current = version(opts.current) if opts.current is not None else None
        found = latest(opts.beta)
        if found is None:
            print("No matching published release." if opts.beta else "No stable release. Use --beta to include test builds.")
            return 0
        key, release = found
        tag = release["tag_name"]
        print(f"Latest matching release {tag}\n{WEB}/tag/{tag}")
        if current and key <= current:
            print("No newer version on this channel.")
            return 0
        if current:
            print(f"Update available for {opts.current}.")
        if opts.download is not None:
            path, digest = download(release, opts.platform or target_for_host(), opts.download)
            print(f"Verified SHA-256 {digest}\nSaved {path}\nReview signing status before installing manually.")
        return 0
    except (UpdateError, OSError, ValueError) as exc:
        print(f"Update check failed. {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
