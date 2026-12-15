# Sourced by tools/wcl: the Wine environment the toolchain runs in. Needs ROOT; sets
# TC, WINEPREFIX, WINEDEBUG, INCLUDE and LIB, and defines winpath.

TC="$ROOT/toolchain/vc6sp3"

# The compiler's output depends on the paths it is given, so it sees the repo as drive
# Y: wherever the checkout lives.
winpath() {
    case "$1" in
        "$ROOT") echo 'Y:\' ;;
        "$ROOT"/*) local rel="${1#"$ROOT"/}"; echo "Y:\\${rel//\//\\}" ;;
        *) echo "Z:${1//\//\\}" ;;
    esac
}

export WINEPREFIX="$ROOT/toolchain/wineprefix"
export WINEDEBUG=-all
# Workers can start together after a checkout is copied. Rename a complete
# symlink into place so a second worker never sees a half-updated mapping.
if [ "$(readlink "$WINEPREFIX/dosdevices/y:" 2>/dev/null)" != "$ROOT" ]; then
    (
        devices="$WINEPREFIX/dosdevices"
        tmp="$(mktemp -d "$devices/.drive.XXXXXXXX")"
        trap 'rm -f "$tmp/y:"; rmdir "$tmp"' EXIT
        ln -s "$ROOT" "$tmp/y:"
        # BSD mv reports identical targets if another worker won the race.
        if ! error=$(mv -f "$tmp/y:" "$devices/" 2>&1); then
            [ "$(readlink "$devices/y:")" = "$ROOT" ] || { echo "$error" >&2; exit 1; }
        fi
    )
fi
export INCLUDE="$(winpath "$TC/INCLUDE");$(winpath "$TC/MFC/INCLUDE");$(winpath "$TC/ATL/INCLUDE")"
export LIB="$(winpath "$TC/LIB")"
