#!/bin/bash
set -eu
cd "$(dirname "$0")"
app="$HOME/Applications/RibbonBar.app"
resources="$HOME/Library/Application Support/RibbonBar"
if [ -e "$app" ]; then
  echo 'An existing RibbonBar app was found. Quit it and move it aside before installing.' >&2
  exit 1
fi
bash build.sh
mkdir -p "$resources" "$HOME/Applications"
cp studio.html default.json catalog.json "$resources/"
ditto gallery "$resources/gallery"
ditto build/RibbonBar.app "$app"
if [ "${1:-}" = "--login" ]; then
  mkdir -p "$HOME/Library/LaunchAgents"
  python3 login.py
  launchctl bootstrap "gui/$(id -u)" "$HOME/Library/LaunchAgents/local.ribbonbar.RibbonBar.plist"
else
  open "$app"
fi
