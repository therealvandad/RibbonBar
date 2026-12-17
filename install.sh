#!/bin/bash
set -eu
cd "$(dirname "$0")"
app="$HOME/Applications/RibbonBar.app"
if [ -e "$app" ]; then
  echo 'An existing RibbonBar app was found. Quit it and move it aside before installing.' >&2
  exit 1
fi
bash build.sh
mkdir -p "$HOME/Applications"
ditto build/RibbonBar.app "$app"
if [ "${1:-}" = "--login" ]; then
  mkdir -p "$HOME/Library/LaunchAgents"
  python3 login.py
  launchctl bootstrap "gui/$(id -u)" "$HOME/Library/LaunchAgents/local.ribbonbar.RibbonBar.plist"
else
  open "$app"
fi
