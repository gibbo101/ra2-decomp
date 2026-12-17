#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Rebuild the CD 1.001 image from fresh objects, then compare the entire file.
set -euo pipefail

cd "$(dirname "$0")/../.."
ROOT=$PWD
: "${RA2_DXGUID_LIB:?Set RA2_DXGUID_LIB to the absolute path of DirectX 6.1 LIB/DXGUID.LIB}"
if [[ -e build/exelink || -L build/exelink ]]; then
    echo "Use a clean checkout without build/exelink. Existing outputs are left intact." >&2
    exit 1
fi

uv run --frozen python - <<'PY'
import hashlib
import os
from pathlib import Path

inputs = {
    "orig/gamemd.exe": "b29c47a94d6d414fad3b53ab0f9ebcd0ce22f0a98ca2be6f0c6920c4dd7e2fe2",
    os.environ["RA2_DXGUID_LIB"]: "92944ec5d1d68779f907d9c95557a2e70d01bb32220c79aefb8b780174ebd492",
}
for path, expected in inputs.items():
    if not Path(path).is_file() or hashlib.sha256(Path(path).read_bytes()).hexdigest() != expected:
        raise SystemExit(f"Missing or unexpected input {path} (expected SHA-256 {expected})")
PY

source tools/wineenv.sh
uv run --frozen tools/exelink/build.py --jobs "${JOBS:-6}"
uv run --frozen tools/exelink/build.py --jobs "${JOBS:-6}" --retail-text
grouped=(build/exelink/obj_grouped_*)
if [[ ${#grouped[@]} != 1 || ! -s "${grouped[0]}/objects.json" ]]; then
    echo "Expected one retail-text object inventory." >&2
    exit 1
fi
uv run --frozen tools/exelink/prepare.py --objdir "${grouped[0]}"

# The native ordering passes use the placement map from the ordinary objects.
uv run --frozen tools/exelink/link.py --objdir build/exelink/obj --hybrid \
    --source-data --search-literals --source-resources --out build/exelink/hybrid
placement=build/exelink/hybrid/placement.json
test -s "$placement"
out=build/exelink/cd
uv run --frozen tools/exelink/link_diag.py --strict --retail-link --opt NOREF \
    --placement "$placement" --objdir "${grouped[0]}" --out "$out"
uv run --frozen tools/exelink/retail_cd.py --native "$out/strict.exe" --compare orig/gamemd.exe
cmp orig/gamemd.exe "$out/gamemd-cd-1001.exe"
echo "Exact CD 1.001 image verified."
