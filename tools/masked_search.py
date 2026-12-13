# SPDX-License-Identifier: MIT
"""Overlap-aware byte searches for code and archive bodies with relocated fields."""

import re


def pattern(body: bytes, masked: set[int]) -> bytes:
    return b"".join(b"." if k in masked else re.escape(body[k:k + 1]) for k in range(len(body)))


def placements(code: bytes, body: bytes, masked: set[int]):
    """Yield every matching start, including overlapping and entirely wildcard bodies."""
    cuts = [-1, *sorted(i for i in masked if 0 <= i < len(body)), len(body)]
    left, right = max(zip(cuts, cuts[1:]), key=lambda pair: pair[1] - pair[0])
    offset = left + 1
    literal = body[offset:right]
    if not literal:
        yield from range(len(code) - len(body) + 1)
        return

    # The longest literal run must occur in every hit. Check the surrounding
    # bytes only at its candidate starts, even when the body begins with a mask.
    matcher = re.compile(pattern(body, masked), re.S) if len(literal) != len(body) else None
    at = code.find(literal, offset)
    while at >= 0 and at - offset + len(body) <= len(code):
        if matcher is None or matcher.match(code, at - offset):
            yield at - offset
        at = code.find(literal, at + 1)
