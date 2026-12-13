import io
import unittest
from contextlib import redirect_stdout
from unittest.mock import patch

from coord import vtname, vtowner


class VtableQueryTests(unittest.TestCase):
    def query(self, tool, *args):
        tables = {
            0x720000: (".?AVSecond@@", 4, [0x401000]),
            0x710000: (".?AVFirst@@", 0, [0x401000] + [0x402000] * 64 + [0x401000]),
        }
        with patch.object(tool, "Original") as original, redirect_stdout(io.StringIO()) as output:
            original.return_value.rtti.return_value.vtables = tables
            tool.main(args)
        return output.getvalue().splitlines()

    def test_owners_preserve_repeated_and_late_slots_without_reusing_a_previous_hit(self):
        hits = ("0x00401000: .?AVFirst@@ vt=0x00710000 slot=0; .?AVFirst@@ vt=0x00710000 slot=65; "
                ".?AVSecond@@ vt=0x00720000 slot=0")
        self.assertEqual(self.query(vtowner, "401000", "00905A4D", "0x401000"),
                         [hits, "0x00905A4D: no vtable", hits])

    def test_unknown_and_interior_addresses_do_not_dereference_arbitrary_pointers(self):
        self.assertEqual(self.query(vtname, "0", "710000", "710004", "ffffffff"),
                         ["0x00000000: ?", "0x00710000: .?AVFirst@@", "0x00710004: ?", "0xFFFFFFFF: ?"])
