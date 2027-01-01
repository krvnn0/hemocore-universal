#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$(readlink -f "$0")")"
./build.sh
if [[ "${1:-}" == --check ]]; then exit 0; fi
install -Dm755 hemocore-universal "$HOME/.local/bin/hemocore-universal"
install -Dm644 assets/hemocore.svg "$HOME/.local/share/icons/hicolor/scalable/apps/hemocore-universal.svg"
desktop="$HOME/.local/share/applications/hemocore-universal.desktop"
mkdir -p "$(dirname "$desktop")"
cat > "$desktop" <<ENTRY
[Desktop Entry]
Type=Application
Name=Hemocore Universal
Exec="$HOME/.local/bin/hemocore-universal"
Icon=hemocore-universal
Categories=System;Monitor;
Terminal=false
ENTRY
