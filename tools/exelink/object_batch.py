# SPDX-License-Identifier: MIT
"""Keep intermediate COFF images in memory until the final LINK inputs are known."""


def read_object(path, pending):
    if pending is not None and path in pending:
        return pending[path]
    return path.read_bytes()


def stage_object(path, data, pending):
    """Standalone passes write immediately. A batch only writes selected paths at the end."""
    if pending is None:
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
    else:
        pending[path] = data


def materialize(objects, pending):
    for path in objects:
        if path in pending:
            stage_object(path, pending.pop(path), None)
