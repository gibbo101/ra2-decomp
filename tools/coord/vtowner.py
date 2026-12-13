"""List the RTTI vtables and slots holding each hex function address."""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
from check import Original  # noqa: E402


def main(args):
    targets = [int(arg, 16) for arg in args]
    owners = {target: [] for target in targets}
    tables = Original().rtti().vtables
    for vt, (name, _, slots) in sorted(tables.items()):
        for index, address in enumerate(slots):
            if address in owners:
                owners[address].append(f"{name} vt=0x{vt:08X} slot={index}")
    for target in targets:
        print(f"0x{target:08X}:", "; ".join(owners[target]) or "no vtable")


if __name__ == "__main__":
    main(sys.argv[1:])
