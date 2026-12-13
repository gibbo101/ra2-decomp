from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch

from coord import land


class LandingTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        self.data = self.root / "data"
        self.data.mkdir()
        for name in ["attempts.csv", "modules.csv", "manifest.csv"]:
            (self.data / name).write_text("previous")
        (self.data / "progress.csv").write_text("address,name,result,size,source,symbol\n0x00401000,F,MATCH,1,src/f.cpp,_F\n")
        self.gate = self.root / "gate"
        self.gate.write_text("0x00401000 F: MATCH (1/1 bytes) _F\n1 of 1 functions match (1 of 1 bytes)\nLANDING-GATE valid\n")
        self.journal = self.root / "journal"
        self.journal.touch()

    def test_requires_complete_gate_for_current_inputs(self):
        with patch.object(land, "fingerprint", return_value="valid"):
            self.assertEqual(land.check_log(self.root, self.gate), "LANDING-GATE valid")
            self.gate.write_text("LANDING-GATE valid\n")
            with self.assertRaisesRegex(ValueError, "cover"):
                land.check_log(self.root, self.gate)
            self.gate.write_text("")
            with self.assertRaisesRegex(ValueError, "completed"):
                land.check_log(self.root, self.gate)

    def test_address_summary_cannot_hide_a_missing_source_row(self):
        with (self.data / "progress.csv").open("a") as f:
            f.write("0x00401000,Alias,MATCH,1,src/alias.cpp,_Alias\n")
        count = ("1 of 1 functions match (1 of 1 bytes)", [])
        with patch.object(land, "fingerprint", return_value="valid"), \
             patch.object(land.checkall, "retail_totals", create=True, return_value=count):
            with self.assertRaisesRegex(ValueError, "cover"):
                land.check_log(self.root, self.gate)
            self.gate.write_text("0x00401000 Alias: MATCH (1/1 bytes) _Alias\n" + self.gate.read_text())
            self.assertEqual(land.check_log(self.root, self.gate), "LANDING-GATE valid")

    def test_generator_failure_never_publishes_or_cleans(self):
        with patch.object(land, "ROOT", self.root), patch.object(land, "fingerprint", return_value="valid"), \
                patch.object(land.sys, "argv", ["land.py", "date", str(self.gate), str(self.journal)]), \
                patch.object(land.subprocess, "run") as run:
            def command(args, **kwargs):
                if str(args[1]).endswith("manifest.py"):
                    raise subprocess.CalledProcessError(1, args)
            run.side_effect = command
            with self.assertRaises(subprocess.CalledProcessError):
                land.main()
            self.assertFalse(any("stale.py" in str(call.args) for call in run.call_args_list))
            for name in ("attempts.csv", "modules.csv", "manifest.csv"):
                self.assertEqual((self.data / name).read_text(), "previous")

    def test_gate_stamp_covers_assembly_boundaries_and_reconstruction_approval(self):
        for name in ("orig/gamemd.exe", "data/functions.csv", "data/names.csv", "data/symbols.csv",
                     "data/library.csv", "data/exe_patches.csv", "data/asm_objects.csv",
                     "data/reconstructed.csv", "tools/wcl", "tools/wml", "tools/wineenv.sh"):
            path = self.root / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.touch()
        with patch.object(subprocess, "check_output", return_value=b"fixed checkout"):
            stamp = land.fingerprint(self.root)
            self.gate.write_text(self.gate.read_text().replace("valid", stamp))
            land.check_log(self.root, self.gate)
            for name in ("asm_objects.csv", "reconstructed.csv"):
                with self.subTest(name=name):
                    (self.data / name).write_text("changed")
                    with self.assertRaisesRegex(ValueError, "completed"):
                        land.check_log(self.root, self.gate)
                    (self.data / name).write_bytes(b"")
