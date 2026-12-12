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
