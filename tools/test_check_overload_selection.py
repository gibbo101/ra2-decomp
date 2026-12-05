"""The overload fast path must return the same match or best partial."""
import unittest
from types import SimpleNamespace
from unittest.mock import patch

import check


class OverloadSelection(unittest.TestCase):
    address = 0x401000

    def select(self, rows, prefer=None, taken=()):
        picks = [(SimpleNamespace(name=name),) for name, _ in rows]
        results = dict(rows)
        def compare_one(orig, obj, raw, address, name, names, local, pick, score):
            return results[pick[0].name]
        with patch.object(check, 'candidates', return_value=picks), \
                patch.object(check, 'compare_one', side_effect=compare_one) as compare:
            best = check.compare(None, None, b'', self.address, 'overload', {}, {},
                                 prefer=prefer, taken=set(taken))
        return best.symbol, [call.args[7][0].name for call in compare.call_args_list]

    def result(self, name, same=True, wrong=0, ratio=0.0):
        return check.Result(self.address, 'overload', 1, 1, same, name,
                            mismatched_refs=wrong, ratio=ratio)

    def test_known_exact_match_wins_even_if_taken(self):
        rows = [(name, self.result(name)) for name in ('first', 'known', 'third')]
        self.assertEqual(self.select(rows, {'known': self.address}, ['known']), ('known', ['known']))

    def test_wrong_target_does_not_hide_a_later_exact_match(self):
        rows = [('wrong', self.result('wrong', wrong=1)), ('exact', self.result('exact'))]
        self.assertEqual(self.select(rows, {'wrong': self.address}), ('exact', ['wrong', 'exact']))

    def test_no_exact_match_preserves_byte_score_then_tie_order(self):
        rows = [('near', self.result('near', same=False, ratio=.99)),
                ('a', self.result('a', wrong=1, ratio=.8)),
                ('b', self.result('b', wrong=1, ratio=.8))]
        self.assertEqual(self.select(rows, {'near': self.address}, ['a'])[0], 'b')
        self.assertEqual(self.select(rows)[0], 'a')
