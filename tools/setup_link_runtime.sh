#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Optional VC6 LINK runtime for native NOREF imports. Leave the compiler's
# Wine prefix and any user-supplied WINEPREFIX alone.
set -euo pipefail

tc="$(cd "$(dirname "$0")/../toolchain" && pwd)"
iso="$tc/downloads/en_vs6_ent_cd1.iso"
prefix="$tc/wineprefix-link"
if [ -e "$prefix" ]; then
    echo "$prefix already exists, leaving it unchanged."
    exit 0
fi
if [ ! -f "$iso" ]; then
    echo "Missing $iso. Run tools/setup_toolchain.sh first." >&2
    exit 1
fi
sevenzip="$(command -v 7z || command -v 7zz)"
tmp="$(mktemp -d "$tc/link.XXXXXXXX")"
trap 'rm -rf "$tmp"' EXIT
"$sevenzip" e -so "$iso" OS/SYSTEM/MSVCRT.DLL > "$tmp/msvcrt.dll"
echo "fb6260b07c05bdbcb6928156da514be5b6b69f095b335692ba46c561d85bd5f8  $tmp/msvcrt.dll" | sha256sum -c -

export WINEPREFIX="$tmp/prefix" WINEARCH="${WINEARCH:-win64}" WINEDEBUG=-all
wineboot -i
wineserver -w
system="$WINEPREFIX/drive_c/windows/system32"
if [ -d "$WINEPREFIX/drive_c/windows/syswow64" ]; then
    system="$WINEPREFIX/drive_c/windows/syswow64"
fi
# Replace only the 32-bit runtime in the newly created prefix.
mv -f "$tmp/msvcrt.dll" "$system/msvcrt.dll"
mv "$WINEPREFIX" "$prefix"
echo "VC6 LINK runtime ready in $prefix"
