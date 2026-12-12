"""Print the decorated RTTI name at each hex vtable address."""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
from check import Original  # noqa: E402


def main(args):
    tables = Original().rtti().vtables
    for arg in args:
        vt = int(arg, 16)
        print(f"0x{vt:08X}:", tables[vt][0] if vt in tables else "?")


if __name__ == "__main__":
    main(sys.argv[1:])
