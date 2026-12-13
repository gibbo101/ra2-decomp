#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compare VC6 class hierarchies by type name across native links, ignoring relocation."""
import argparse
import struct
from pathlib import Path

import prepare
from data_layout import Image


def hierarchy(image, name, info):
    """Keep repeated base subobjects in order, including each displacement and attributes."""
    locators = info["locators"]
    addresses = {int(loc["class_hierarchy_va"], 16) for loc in locators}
    if len(addresses) != 1:
        raise ValueError(f"ambiguous hierarchy for {name}")
    address, = addresses

    def words(va, count):
        data = image.read(va, 4 * count)
        if data is None:
            raise ValueError(f"unmapped RTTI record for {name} at {va:#x}")
        return struct.unpack(f"<{count}I", data)

    signature, attributes, count, array = words(address, 4)
    if not 0 < count < 256:
        raise ValueError(f"invalid base count for {name} at {address:#x}")
    bases = []
    for record in words(array, count):
        descriptor, *fields = words(record, 6)
        mangled, end, _ = image.data_from(descriptor + 8).partition(b"\0")
        if not end or not mangled.startswith(b".?A"):
            raise ValueError(f"invalid base type for {name} at {descriptor:#x}")
        bases.append((mangled.decode("latin-1"), *fields))
    if bases[0][0] != name:
        raise ValueError(f"wrong root type for {name} at {address:#x}")
    offsets = sorted((loc["base_offset"], loc["cd_offset"]) for loc in locators)
    return address, dict(signature=signature, attributes=attributes, locators=offsets, bases=bases)


def hierarchies(data):
    image = Image(data)
    classes = prepare.rtti_classes(image.data)["classes"]
    if not classes:
        raise ValueError("no RTTI classes in the image")
    return {name: hierarchy(image, name, info) for name, info in classes.items()}


def differences(before, after):
    for name in sorted(before.keys() | after.keys()):
        if name not in before:
            yield f"{name} added"
        elif name not in after:
            yield f"{name} missing"
        else:
            old_va, old = before[name]
            new_va, new = after[name]
            changed = [key for key in old if old[key] != new[key]]
            if changed:
                if "attributes" in changed:
                    changed[changed.index("attributes")] = (
                        f"attributes {old['attributes']:#x} -> {new['attributes']:#x}")
                yield f"{name} ({old_va:#010x} -> {new_va:#010x}) {', '.join(changed)}"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("baseline", type=Path)
    parser.add_argument("candidates", nargs="+", type=Path)
    args = parser.parse_args()
    failed = False
    try:
        before = hierarchies(args.baseline.read_bytes())
        for path in args.candidates:
            after = hierarchies(path.read_bytes())
            changes = list(differences(before, after))
            print(f"{path}: {len(before)} baseline classes, {len(after)} linked, {len(changes)} differences")
            for line in changes:
                print(" ", line)
            failed |= bool(changes)
    except (OSError, ValueError, KeyError, struct.error) as error:
        parser.error(str(error))
    return int(failed)


if __name__ == "__main__":
    raise SystemExit(main())
