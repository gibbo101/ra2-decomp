# SPDX-License-Identifier: MIT
"""Exercise the drive mapping without installing or running Wine."""

from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import os
import shutil
import subprocess
import tempfile
import unittest


@unittest.skipUnless(os.name == "posix" and shutil.which("bash"), "Wine wrapper requires bash")
class WineDriveTests(unittest.TestCase):
    def test_parallel_workers_replace_copied_mapping(self):
        shell = Path(__file__).with_name("wineenv.sh")
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "new checkout"
            old = Path(temp) / "old checkout"
            old.mkdir()
            devices = root / "toolchain/wineprefix/dosdevices"
            devices.mkdir(parents=True)
            drive = devices / "y:"
            drive.symlink_to(old)
            # Hold all workers after the first read, as on a cold parallel build.
            script = """
set -eu
ROOT=$1
readlink() {
    local value
    value=$(command readlink "$1")
    touch "$ROOT/worker-$$"
    for i in {1..500}; do
        set -- "$ROOT"/worker-*
        if [ "$#" -eq 6 ]; then break; fi
        sleep 0.01
    done
    [ "$#" -eq 6 ] || exit 1
    printf '%s\\n' "$value"
}
. "$2"
test "$(command readlink "$WINEPREFIX/dosdevices/y:")" = "$ROOT"
"""
            def start(_):
                subprocess.run(["bash", "-c", script, "worker", root, shell],
                               check=True, timeout=15)
            with ThreadPoolExecutor(6) as pool:
                list(pool.map(start, range(6)))
            self.assertEqual(drive.resolve(), root.resolve())
            self.assertEqual(list(devices.iterdir()), [drive])
            self.assertFalse(list(old.iterdir()))

    def test_existing_prefix_gets_the_fixed_temp_once(self):
        shell = Path(__file__).with_name("wineenv.sh")
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "checkout"
            prefix = root / "toolchain/wineprefix"
            (prefix / "dosdevices").mkdir(parents=True)
            (prefix / "system.reg").touch()
            bin_dir = Path(temp) / "bin"
            bin_dir.mkdir()
            calls = Path(temp) / "calls"
            fake = bin_dir / "wine"
            fake.write_text(f'#!/bin/sh\nprintf "%s\\n" "$*" >> "{calls}"\n')
            fake.chmod(0o755)
            env = dict(os.environ, PATH=f"{bin_dir}{os.pathsep}{os.environ['PATH']}")
            for _ in range(2):
                subprocess.run(["bash", "-c", 'ROOT=$1; . "$2"', "worker", root, shell],
                               check=True, timeout=15, env=env)
            temp_dir = "C:\\windows\\temp\\ra2-decomp-vc6"
            self.assertEqual(calls.read_text().splitlines(),
                             [f"reg add HKCU\\Environment /v {name} /d {temp_dir} /f" for name in ("TEMP", "TMP")])
            self.assertTrue((prefix / "drive_c/windows/temp/ra2-decomp-vc6").is_dir())

    def test_missing_prefix_runs_no_wine(self):
        shell = Path(__file__).with_name("wineenv.sh")
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "checkout"
            (root / "toolchain/wineprefix/dosdevices").mkdir(parents=True)
            bin_dir = Path(temp) / "bin"
            bin_dir.mkdir()
            ran = Path(temp) / "ran"
            (bin_dir / "wine").write_text(f'#!/bin/sh\ntouch "{ran}"\n')
            (bin_dir / "wine").chmod(0o755)
            env = dict(os.environ, PATH=f"{bin_dir}{os.pathsep}{os.environ['PATH']}")
            subprocess.run(["bash", "-c", 'ROOT=$1; . "$2"', "worker", root, shell], check=True, timeout=15, env=env)
            self.assertFalse(ran.exists())
