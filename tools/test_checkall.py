"""Exercise the merge gate with real child processes and synthetic checker output."""

import contextlib
import csv
import io
import json
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

import checkall


class MergeGateTests(unittest.TestCase):
    def setUp(self):
        self.root = Path(tempfile.mkdtemp(prefix="checkall-test-"))
        for directory in ("src", "tools", "data"):
            (self.root / directory).mkdir()
        self.files = []
        self.write("tools/check.py", """import json, pathlib, sys
assert sys.argv[2:] == ['--summary']
case = json.loads(pathlib.Path(sys.argv[1]).read_text())
print(case['stdout'], end='')
print(case.get('stderr', ''), end='', file=sys.stderr)
sys.exit(case['exit'])
""")
        self.progress = self.root / "data/progress.csv"
        self.write("data/progress.csv", "address,name,result,size,source,symbol\n"
                   "0x00401000,First,MATCH,1,src/example.cpp,_First\n"
                   "0x00401010,Second,MATCH,1,src/example.cpp,_Second\n")

    def tearDown(self):
        for path in self.files:
            path.unlink(missing_ok=True)
        for directory in ("src", "tools", "data"):
            (self.root / directory).rmdir()
        self.root.rmdir()

    def write(self, relative, text):
        path = self.root / relative
        path.write_text(text)
        if path not in self.files:
            self.files.append(path)

    def child(self, output, exit_code=0, name="example.cpp", stderr=""):
        self.write(f"src/{name}", json.dumps(dict(stdout=output, exit=exit_code, stderr=stderr)))

    def match(self, address="0x00401000", name="First"):
        return f"{address} {name}: MATCH (1/1 bytes) _{name}\n"

    def complete(self, count, failures=0):
        return f"CHECK-SUMMARY: checked={count} failed={failures}\n"

    def baseline(self):
        return self.match() + self.match("0x00401010", "Second")

    def run_gate(self, record=False, baseline=None):
        original = self.progress.read_bytes()
        output = io.StringIO()
        argv = ["checkall.py", *(["--record"] if record else []), *(["--baseline", baseline] if baseline else [])]
        with patch.object(checkall, "ROOT", self.root), \
             patch.object(checkall, "PROGRESS", self.progress), \
             patch.object(checkall.sys, "argv", argv), contextlib.redirect_stdout(output):
            with self.assertRaises(SystemExit) as result:
                checkall.main()
        if result.exception.code != 0:
            self.assertEqual(original, self.progress.read_bytes())
        return result.exception.code, output.getvalue()

    def test_all_prior_matches_pass_and_record(self):
        self.child(self.baseline() + self.complete(2))
        code, _ = self.run_gate(record=True)
        self.assertEqual(code, 0)
        with self.progress.open() as stream:
            self.assertEqual(len(list(csv.DictReader(stream))), 2)

    def test_disappearing_match_fails_without_rewriting_progress(self):
        self.child(self.match() + self.complete(1))
        code, output = self.run_gate(record=True)
        self.assertEqual(code, 1)
        self.assertIn("0x00401010: previously matched function missing", output)

    def test_base_protects_match_removed_from_working_table(self):
        table = self.progress.read_text()
        self.progress.write_text(table.splitlines(True)[0] + table.splitlines(True)[1])
        self.child(self.match() + self.complete(1))
        with patch.object(checkall.subprocess, "check_output", side_effect=["a" * 40, table]) as git:
            code, output = self.run_gate(record=True, baseline="upstream/main")
        self.assertEqual(code, 1)
        self.assertIn("0x00401010: previously matched function missing", output)
        self.assertEqual(git.call_args.args[0][-1], "a" * 40 + ":data/progress.csv")

    def test_duplicate_across_sources_fails_without_recording(self):
        self.child(self.baseline() + self.complete(2))
        self.child(self.match(name="Other") + self.complete(1), name="other.cpp")
        code, out = self.run_gate(record=True)
        self.assertEqual(code, 1)
        self.assertIn("duplicate retail address: src/example.cpp _First, src/other.cpp _Other", out)
        self.assertIn("2 of 2 functions match (2 of 2 bytes)", out)

    @patch.object(checkall, "SHARED", {"0x004F2C50": {("src/grphmenu.cpp", "_$E12"), ("src/grphmenu2.cpp", "_$E41")}})
    def test_acknowledged_pair_counts_once_and_does_not_hide_a_third_owner(self):
        for module, symbol in checkall.SHARED["0x004F2C50"]:
            self.child(f"0x004F2C50 Init: MATCH (23/23 bytes) {symbol}\n" + self.complete(1),
                       name=Path(module).name)
        self.child(self.baseline() + self.complete(2))
        code, out = self.run_gate(record=True)
        self.assertEqual(code, 0)
        self.assertIn("3 of 3 functions match (25 of 25 bytes)", out)
        with self.progress.open() as f:
            self.assertEqual(len(list(csv.DictReader(f))), 4)
        self.child("0x004F2C50 Init: MATCH (23/23 bytes) _Third\n" + self.complete(1), name="extra.cpp")
        self.assertEqual(self.run_gate(record=True)[0], 1)

    def test_deleted_source_fails_without_rewriting_progress(self):
        self.assertEqual(self.run_gate(record=True)[0], 1)

    def test_matches_may_move_between_sources(self):
        self.child(self.match() + self.complete(1), name="moved.cpp")
        self.child(self.match("0x00401010", "Second") + self.complete(1), name="second.asm")
        self.assertEqual(self.run_gate(record=True)[0], 0)

    def test_data_only_assembly_is_left_to_the_linker(self):
        assembly_data = self.root / "src/asmdata"
        assembly_data.mkdir()
        data = assembly_data / "tables.asm"
        try:
            data.write_text(".data\n")
            self.child(self.baseline() + self.complete(2), name="code.asm")
            code, output = self.run_gate()
            self.assertEqual(code, 0, output)
        finally:
            data.unlink(missing_ok=True)
            assembly_data.rmdir()

    def test_zero_function_object_requires_data_only_completion(self):
        self.child(self.baseline() + self.complete(2))
        self.child(self.complete(0), name="data.cpp")
        self.assertEqual(self.run_gate()[0], 1)
        self.child(self.complete(0).rstrip() + " data-only\n", name="data.cpp")
        self.assertEqual(self.run_gate()[0], 0)
        self.child(self.complete(0).rstrip() + " data-only\n", exit_code=1, name="data.cpp")
        self.assertEqual(self.run_gate()[0], 1)

    def test_new_partial_is_allowed_and_recorded(self):
        partial = "0x00401020 Third: 82.1% (3/4 bytes) _Third\n"
        self.child(self.baseline() + partial + self.complete(3, 1), exit_code=1)
        self.assertEqual(self.run_gate(record=True)[0], 0)
        self.assertIn("82.1%", self.progress.read_text())

    def test_previous_match_regressing_fails(self):
        partial = "0x00401010 Second: 82.1% (3/4 bytes) _Second\n"
        self.child(self.match() + partial + self.complete(2, 1), exit_code=1)
        self.assertEqual(self.run_gate(record=True)[0], 1)

    def test_crash_after_matches_fails(self):
        self.child(self.baseline(), exit_code=1, stderr="synthetic traceback\n")
        code, output = self.run_gate(record=True)
        self.assertEqual(code, 1)
        self.assertIn("synthetic traceback", output)

    def test_crash_after_new_partial_is_not_a_completed_partial_run(self):
        self.child(self.baseline() + "0x00401020 Third: 82.1% (3/4 bytes) _Third\n", exit_code=1)
        self.assertEqual(self.run_gate(record=True)[0], 1)

    def test_error_exit_with_success_summary_fails(self):
        self.child(self.baseline() + self.complete(2), exit_code=1)
        self.assertEqual(self.run_gate(record=True)[0], 1)

    def test_nonstandard_exit_with_complete_output_fails(self):
        self.child(self.baseline() + self.complete(2), exit_code=137)
        self.assertEqual(self.run_gate(record=True)[0], 1)

    def test_zero_exit_without_completion_fails(self):
        self.child(self.baseline())
        self.assertEqual(self.run_gate(record=True)[0], 1)

    def test_missing_result_from_completed_run_fails(self):
        self.child(self.baseline() + self.complete(3))
        self.assertEqual(self.run_gate(record=True)[0], 1)

    def test_multiple_completion_records_fail(self):
        self.child(self.baseline() + self.complete(2) + self.complete(2))
        self.assertEqual(self.run_gate(record=True)[0], 1)

    def test_unaccounted_failure_fails(self):
        self.child(self.baseline() + self.complete(2, 1), exit_code=1)
        self.assertEqual(self.run_gate(record=True)[0], 1)

    def test_warnings_remain_nonfatal(self):
        warning = "0x00401000 First: warning: synthetic class warning\n"
        self.child(self.baseline() + warning + self.complete(2))
        self.assertEqual(self.run_gate(record=True)[0], 0)

    def test_duplicate_claim_remains_fatal(self):
        diagnostic = "0x00401020 Third: same compiled function as 0x00401000 First\n"
        self.child(diagnostic + self.baseline() + self.complete(2, 1), exit_code=1)
        code, output = self.run_gate(record=True)
        self.assertEqual(code, 1)
        self.assertIn(diagnostic.strip(), output)

    def test_wrong_template_class_remains_fatal(self):
        diagnostic = "0x00401000 First: a slot of Other in the exe, not of First\n"
        self.child(self.baseline() + diagnostic + self.complete(2, 1), exit_code=1)
        code, output = self.run_gate(record=True)
        self.assertEqual(code, 1)
        self.assertIn(diagnostic.strip(), output)

    def test_new_wrong_target_is_a_completed_partial(self):
        partial = "0x00401020 Third: WRONG TARGETS (4/4 bytes) _Third\n"
        self.child(self.baseline() + partial + self.complete(3, 1), exit_code=1)
        self.assertEqual(self.run_gate(record=True)[0], 0)
        self.assertIn("WRONG TARGETS", self.progress.read_text())

    def reconstructed(self, address="0x00401020", name="Third"):
        return f"{address} {name}: RECONSTRUCTED (4/4 bytes) _{name}\n"

    def test_reconstruction_is_recorded_and_counted_apart_from_matches(self):
        self.child(self.baseline() + self.complete(2))
        self.child(self.reconstructed() + self.complete(1), name="ra2asm.asm")
        code, out = self.run_gate(record=True)
        self.assertEqual(code, 0)
        self.assertIn("2 of 2 functions match (2 of 2 bytes), 1 reconstructed", out)
        with self.progress.open() as f:
            rows = {r["address"]: r["result"] for r in csv.DictReader(f)}
        self.assertEqual(rows["0x00401020"], "RECONSTRUCTED")

    def recorded_reconstruction(self):
        with self.progress.open("a") as f:
            f.write("0x00401020,Third,RECONSTRUCTED,4,src/ra2asm.asm,_Third\n")

    def test_recorded_reconstruction_regressing_fails(self):
        self.recorded_reconstruction()
        self.child(self.baseline() + self.complete(2))
        self.child("0x00401020 Third: 82.1% (3/4 bytes) _Third\n" + self.complete(1, 1),
                   exit_code=1, name="ra2asm.asm")
        code, out = self.run_gate(record=True)
        self.assertEqual(code, 1)
        self.assertIn("no longer matching: 0x00401020 Third", out)

    def test_recorded_reconstruction_disappearing_fails(self):
        self.recorded_reconstruction()
        self.child(self.baseline() + self.complete(2))
        code, out = self.run_gate(record=True)
        self.assertEqual(code, 1)
        self.assertIn("0x00401020: previously reconstructed function missing", out)

    def test_match_cannot_turn_into_a_reconstruction(self):
        self.child(self.match() + self.complete(1))
        self.child(self.reconstructed("0x00401010", "Second") + self.complete(1), name="ra2asm.asm")
        self.assertEqual(self.run_gate(record=True)[0], 1)


    def test_lost_reference_cannot_be_offset_by_a_new_one(self):
        import os
        import tempfile
        with tempfile.TemporaryDirectory() as tmp:
            exe = self.root / "orig/gamemd.exe"
            exe.parent.mkdir()
            exe.write_bytes(b"fixture")

            path = str(Path(tmp) / "base.json")
            def output(site):
                return (self.match() + "CHECK-REFERENCES 00401000 " + site + "\n"
                        + self.match("0x00401010", "Second") + "CHECK-REFERENCES 00401010 \n"
                        + self.complete(2))
            self.child(output("1/6/0/405000"))
            with patch.dict(os.environ, RA2_SAVE_REFERENCES=path):
                self.assertEqual(self.run_gate()[0], 0)
            with patch.dict(os.environ, RA2_REQUIRE_REFERENCES=path):
                self.assertEqual(self.run_gate()[0], 0)
                self.child(output("2/6/0/406000"))
                code, log = self.run_gate(record=True)
                self.assertEqual(code, 1)
                self.assertIn("lost proven reference 00401000 1/6/0/405000", log)
            exe.unlink()
            exe.parent.rmdir()


    def record_with(self, outputs):
        """Record with a checker returning `outputs` in turn; the call count and exit code."""
        calls = []

        def run(src):
            calls.append(src)
            out = outputs[min(len(calls), len(outputs)) - 1]
            if isinstance(out, Exception):
                raise out
            return SimpleNamespace(stdout=out, stderr="", returncode=0 if "%" not in out else 1)

        self.child("")
        argv = ["checkall.py", "--record"]
        with patch.object(checkall, "ROOT", self.root), \
             patch.object(checkall, "PROGRESS", self.progress), \
             patch.object(checkall.sys, "argv", argv), contextlib.redirect_stdout(io.StringIO()):
            with self.assertRaises(SystemExit) as result:
                checkall.main(run_source=run)
        return len(calls), result.exception.code

    def test_recorded_rename_is_rechecked(self):
        renamed = self.match() + "0x00401010 Second: MATCH (1/1 bytes) _Renamed\n" + self.complete(2)
        calls, code = self.record_with([renamed])
        self.assertEqual((calls, code), (2, 0))
        self.assertIn("_Renamed", self.progress.read_text())

    def test_rename_that_breaks_once_recorded_keeps_the_old_table(self):
        original = self.progress.read_bytes()
        renamed = self.match() + "0x00401010 Second: MATCH (1/1 bytes) _Renamed\n" + self.complete(2)
        flipped = self.match() + "0x00401010 Second: WRONG TARGETS (1/1 bytes) _Renamed\n" + self.complete(2, 1)
        calls, code = self.record_with([renamed, flipped.replace("WRONG TARGETS", "50.0%")])
        self.assertEqual((calls, code), (2, 1))
        self.assertEqual(original, self.progress.read_bytes())

    def test_record_requires_every_row_to_survive_a_recheck(self):
        original = self.progress.read_bytes()
        renamed = self.baseline().replace("_Second", "_Renamed") + self.complete(2)
        for out in (self.match() + self.complete(1), self.baseline() + self.complete(2)):
            calls, code = self.record_with([renamed, out])
            self.assertEqual((calls, code), (2, 1))
            self.assertEqual(self.progress.read_bytes(), original)

    def test_failed_object_read_during_recheck_rolls_back_progress(self):
        original = self.progress.read_bytes()
        renamed = self.baseline().replace("_Second", "_Renamed") + self.complete(2)
        with self.assertRaisesRegex(OSError, "unreadable"):
            self.record_with([renamed, OSError("unreadable")])
        self.assertEqual(self.progress.read_bytes(), original)

    def test_record_rechecks_proven_references_after_a_rename(self):
        import hashlib
        import os
        original = self.progress.read_bytes()
        site = "00401000 1/6/0/401010"
        with tempfile.TemporaryDirectory(dir=self.root) as tmp:
            path = Path(tmp) / "base.json"
            path.write_text(json.dumps(dict(version=1, exe=hashlib.sha256(b"fixture").hexdigest(),
                                            sites=[site])))
            exe = self.root / "orig/gamemd.exe"
            exe.parent.mkdir()
            exe.write_bytes(b"fixture")
            first = (self.match() + "CHECK-REFERENCES " + site + "\n"
                     + self.match("0x00401010", "Second").replace("_Second", "_Renamed")
                     + "CHECK-REFERENCES 00401010 \n" + self.complete(2))
            try:
                with patch.dict(os.environ, RA2_REQUIRE_REFERENCES=str(path)):
                    self.assertEqual(self.record_with([first, first.replace(site, "00401000")]), (2, 1))
                    self.assertEqual(self.progress.read_bytes(), original)
                    self.assertEqual(self.record_with([first]), (2, 0))
            finally:
                exe.unlink()
                exe.parent.rmdir()

    def test_unchanged_symbols_are_not_rechecked(self):
        calls, code = self.record_with([self.baseline() + self.complete(2)])
        self.assertEqual((calls, code), (1, 0))


if __name__ == "__main__":
    unittest.main()
