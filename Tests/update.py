"""Offline release fixtures. No account, network, gh or actual installers required."""

import contextlib
import hashlib
import io
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from Tools import update as u

DATA = b"fixture, never executed"
HASH = hashlib.sha256(DATA).hexdigest()


def release(tag, **extra):
    return {"draft": False, "tag_name": tag, "prerelease": "-beta." in tag, **extra}


class Updates(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.folder = Path(tmp.name).resolve()
        self.name = "RIFT-0.16.0-macOS.pkg"
        self.path = self.folder / self.name
        self.manifest = f"{HASH}  {self.name}\n".encode()
        self.bodies = {125: self.manifest, 126: DATA}
        self.assets = []
        for number, name in [(125, u.SUMS), (126, self.name)]:
            data = self.bodies[number]
            self.assets.append({"name": name, "id": number, "state": "uploaded",
                                "size": len(data), "browser_download_url": "https://invalid.invalid/",
                                "digest": "sha256:" + hashlib.sha256(data).hexdigest()})
        self.beta = release("v0.16.0-beta.10", assets=self.assets)
        self.pages = [[release("v0.15.0"), self.beta]]
        self.requests = []
        self.runner = patch.object(u.subprocess, "run", side_effect=self.fake_gh)
        self.mock = self.runner.start()
        self.addCleanup(self.runner.stop)

    def fake_gh(self, cmd, **kwargs):
        self.assertEqual(cmd[:6], ["gh", "api", "--hostname", "github.com", "--method", "GET"])
        self.assertTrue(kwargs["check"])
        self.assertFalse(kwargs.get("shell"))
        endpoint = cmd[6]
        self.requests.append(endpoint)
        prefix = "repos/maximprokopchuk/RiftAmp/releases"
        if endpoint.startswith(prefix + "?per_page=100&page="):
            reply = json.dumps(self.pages[int(endpoint.split("=")[-1])-1]).encode()
        else:
            self.assertEqual(cmd[7:], ["--header", "Accept: application/octet-stream"])
            self.assertIn(endpoint, [f"{prefix}/assets/{n}" for n in self.bodies])
            reply = self.bodies[int(endpoint.split("/")[-1])]
        kwargs["stdout"].write(reply)

    def run_cli(self, *args):
        buf = io.StringIO()
        with contextlib.redirect_stdout(buf), contextlib.redirect_stderr(buf):
            code = u.main(args)
        return code, buf.getvalue()

    def save(self, current="0.15.0", directory=None):
        return self.run_cli("--beta", "--current", current, "--platform", "macos",
                            "--download", str(directory or self.folder))

    def test_numeric_version_order_and_strict_tag_grammar(self):
        ordered = ["0.9.9", "v0.10.0-beta.2", "v0.10.0-beta.10", "0.10.0", "0.10.1-beta.0"]
        self.assertEqual(ordered, sorted(reversed(ordered), key=u.version))
        for bad in ["v0.01.0", "v1.0", "v1.2.3-beta.01", "v1.2.3-rc.1", "v1.2.3/../abc", "1.2.3\n"]:
            with self.assertRaises(u.UpdateError):
                u.version(bad)

    def test_channels_pagination_and_draft_filter(self):
        self.pages = [[release("v99.0.0", draft=True)] * 100,
                      [release("v99.0.0", prerelease=True), release("v90.0.0-beta.1", prerelease=False),
                       release("v8.0.0/../../test"), release("v0.14.2"), self.beta, release("v0.16.0-beta.2")]]
        self.assertEqual(u.latest(False)[1]["tag_name"], "v0.14.2")
        self.assertEqual(u.latest(True)[1]["tag_name"], self.beta["tag_name"])
        self.assertEqual(len(self.requests), 4)
        self.pages = [[self.beta]]
        self.assertIsNone(u.latest(False))

    def test_check_only_and_no_downgrades(self):
        code, message = self.run_cli("--beta", "--current", "v0.16.0-beta.2")
        self.assertEqual(code, 0)
        self.assertIn("Update available", message)
        for tag in ["v0.16.0-beta.10", "0.16.0", "1.0.0"]:
            self.assertEqual(self.save(tag)[0], 0)
        self.assertTrue(all("?per_page" in s for s in self.requests))
        self.assertEqual(list(self.folder.iterdir()), [])
        with self.assertRaises(SystemExit):
            self.run_cli("--down", str(self.folder))
        with self.assertRaises(SystemExit):
            self.run_cli("--download", str(self.folder))

    def test_exact_package_names_and_architecture(self):
        for target, suffix in zip(["macos", "windows", "deb", "rpm", "tar"],
                                  ["macOS.pkg", "Windows-x64.exe", "Linux-amd64.deb",
                                   "Linux-x86_64.rpm", "Linux-x86_64.tar.gz"]):
            self.assertEqual(u.package_name(self.beta["tag_name"], target), "RIFT-0.16.0-" + suffix)
        with patch.object(u.platform, "system", return_value="Linux"), patch.object(u.platform, "machine", return_value="arm64"):
            with self.assertRaises(u.UpdateError):
                u.target_for_host()

    def test_verified_upgrade_and_no_overwrite(self):
        self.assertEqual(self.save()[0], 0)
        self.assertEqual(self.path.read_bytes(), DATA)
        self.path.write_bytes(b"keep")
        self.assertEqual(self.save()[0], 1)
        self.assertEqual(self.path.read_bytes(), b"keep")
        self.assertEqual(list(self.folder.iterdir()), [self.path])

    def test_optional_digest_and_strict_checksums(self):
        del self.assets[0]["digest"]
        self.assets[1]["digest"] = None
        self.assertEqual(self.save()[0], 0)
        for manifest in (self.manifest * 2, self.manifest.replace(b"macOS", b"macOs"),
                         b"", self.manifest + b"bad line\n", self.manifest.replace(b"RIFT-", b"../RIFT-")):
            with self.assertRaises(u.UpdateError):
                u.checksum(manifest, self.name)

    def test_ambiguous_malformed_or_changed_assets(self):
        for i in [0, 1]:
            for field, value in [("id", "1/../etc"), ("size", -1), ("size", 1 << 30), ("size", 2),
                                 ("digest", "sha256:" + "0"*64), ("state", "new"), ("name", "../asset")]:
                with patch.dict(self.assets[i], {field: value}):
                    self.assertEqual(self.save()[0], 1)
            self.assets.append(self.assets[i].copy())
            self.assertEqual(self.save()[0], 1)
            self.assets.pop()
        self.assets[1]["digest"] = None
        self.bodies[126] = b"x"*len(DATA)
        self.assertEqual(self.save()[0], 1)
        self.assertEqual(list(self.folder.iterdir()), [])

    def test_symlink_refusal(self):
        try:
            self.path.symlink_to(self.folder / "missing")
        except OSError:
            self.skipTest("symlinks unavailable")
        self.assertEqual(self.save()[0], 1)
        self.assertTrue(self.path.is_symlink())
        sub = self.folder / "safe"
        sub.mkdir()
        link = self.folder / "linked"
        link.symlink_to(sub, target_is_directory=True)
        self.assertEqual(self.save(directory=link)[0], 1)
        self.assertEqual(list(sub.iterdir()), [])

    def test_publication_race(self):
        operation = "rename" if os.name == "nt" else "link"
        original = getattr(u.os, operation)

        def create_first(*args, **kwargs):
            self.path.write_bytes(b"won race")
            return original(*args, **kwargs)

        with patch.object(u.os, operation, side_effect=create_first):
            self.assertEqual(self.save()[0], 1)
        self.assertEqual(self.path.read_bytes(), b"won race")
        self.assertEqual(list(self.folder.iterdir()), [self.path])

    def test_cli_failure_is_private(self):
        self.mock.side_effect = subprocess.CalledProcessError(1, ["fake secret"])
        code, message = self.save()
        self.assertEqual(code, 1)
        self.assertNotIn("fake secret", message)
        self.assertEqual(list(self.folder.iterdir()), [])


if __name__ == "__main__":
    unittest.main()
