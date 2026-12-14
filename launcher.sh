#!/usr/bin/env bash
# Per-user Linux desktop entry. It is independent of the source directory.
set -euo pipefail
root="$(cd -- "$(dirname -- "$0")" && pwd -P)"
home="${XDG_DATA_HOME:-$HOME/.local/share}"
id=io.outpost.Dustline
dir="$home/$id"
entry="$home/applications/$id.desktop"
label="X-Dustline-Installer=1"
if [[ "$home" != /* || "$home" == *$'\n'* || "$home" == *$'\r'* ]]; then
    echo "Expected an absolute data directory on one line." >&2
    exit 2
fi
if [[ -e "$entry" ]] && ! grep -qxF "$label" "$entry"; then
    echo "The existing desktop entry is unrelated to Dustline. Leaving it alone." >&2
    exit 1
fi
if [[ -e "$dir" && ! -f "$dir/.dustline-installed" ]]; then
    echo "The installation path is already in use. Leaving it alone." >&2
    exit 1
fi
case "${1:-install}" in
    --remove)
        rm -f -- "$entry"
        if [[ -f "$dir/.dustline-installed" ]]; then
            rm -f -- "$dir/Dustline" "$dir/icon.svg" "$dir/.dustline-installed"
            rmdir --ignore-fail-on-non-empty -- "$dir"
        fi
        echo "Removed the Dustline launcher. Your save file is unchanged."
        exit 0
        ;;
    install) ;;
    *) echo "Usage  ./launcher.sh [--remove]" >&2; exit 2 ;;
esac
if [[ ! -x "$root/Dustline" || ! -f "$root/icon.svg" ]]; then
    echo "Build Dustline or extract the Linux release first." >&2
    exit 1
fi
install -d -- "$dir" "$home/applications"
touch -- "$dir/.dustline-installed"
tmp="$(mktemp -d "$dir/.install-XXXXXX")"
trap 'rm -rf -- "$tmp"' EXIT
install -m 755 -- "$root/Dustline" "$tmp/Dustline"
install -m 644 -- "$root/icon.svg" "$tmp/icon.svg"
# Double-quote the executable as a single Desktop Entry argument.
path="$(printf '%s' "$dir" | sed -e 's/\\/\\\\/g')"
execpath="$(printf '%s' "$path" | sed -e 's/\\/\\\\/g' -e 's/["`$]/\\\\&/g' -e 's/%/%%/g')"
cat > "$tmp/$id.desktop" <<ENTRY
[Desktop Entry]
Name=Dustline
Comment=Play Operation Glass Sky or fight offline squads in three arenas
Exec="$execpath/Dustline"
Icon=$path/icon.svg
Terminal=false
Type=Application
Categories=Game;ActionGame;
Keywords=Shooter;FPS;Survival;Tactical;
StartupWMClass=$id
$label
ENTRY
if command -v desktop-file-validate >/dev/null; then
    desktop-file-validate "$tmp/$id.desktop"
fi
mv -f -- "$tmp/Dustline" "$tmp/icon.svg" "$dir/"
mv -f -- "$tmp/$id.desktop" "$entry"
printf 'Dustline is ready in your app launcher.\n%s\n' "$entry"
