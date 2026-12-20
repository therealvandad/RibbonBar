#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
app="$PWD/build/RibbonBar.app"
resources="$app/Contents/Resources"
if [[ -d "$app" ]]; then
  previous=$(mktemp -d "$PWD/build/previous.XXXXXX")
  mv "$app" "$previous/"
fi
mkdir -p "$resources" "$app/Contents/MacOS" build/Ribbon.iconset
export MACOSX_DEPLOYMENT_TARGET=13.0
clang -fobjc-arc -framework Cocoa icon.m -o build/icon
build/icon build/Ribbon.iconset
iconutil -c icns build/Ribbon.iconset -o "$resources/Ribbon.icns"
cat > "$app/Contents/Info.plist" <<'XML'
<?xml version="1.0" encoding="UTF-8"?>
<plist version="1.0"><dict>
<key>CFBundleExecutable</key><string>RibbonBar</string>
<key>CFBundleIdentifier</key><string>local.ribbonbar.RibbonBar</string>
<key>CFBundleName</key><string>RibbonBar</string>
<key>CFBundlePackageType</key><string>APPL</string>
<key>CFBundleVersion</key><string>421</string>
<key>CFBundleShortVersionString</key><string>4.2.0</string>
<key>CFBundleIconFile</key><string>Ribbon.icns</string>
<key>LSMinimumSystemVersion</key><string>13.0</string>
<key>LSUIElement</key><true/>
<key>NSScreenCaptureUsageDescription</key><string>Capture a screenshot only when you use a Capture control.</string>
<key>NSMicrophoneUsageDescription</key><string>Show live input level and peak only when you start the microphone meter.</string>
<key>NSAppleEventsUsageDescription</key><string>Preview selected Finder names and control playback, seeking and volume in Music and Spotify.</string>
</dict></plist>
XML
mkdir -p "$app/Contents/Helpers"
swiftc -parse-as-library -O -target arm64-apple-macos26.0 Assistant.swift -o "$app/Contents/Helpers/Ask"
codesign --force -s - "$app/Contents/Helpers/Ask"
cp work.html work.js smart.js studio.html default.json optional.json "$resources/"
ditto gallery "$resources/gallery"
clang -arch arm64 -arch x86_64 -O2 -framework Quartz -framework ImageIO -framework UniformTypeIdentifiers -framework Carbon -framework CoreAudio -framework AVFoundation -framework WebKit -framework QuartzCore -fobjc-arc -framework Cocoa -framework IOKit main.m -o "$app/Contents/MacOS/RibbonBar"
codesign --force -s - "$app"
codesign --verify --strict --deep "$app"
