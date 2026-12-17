#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
app="$PWD/build/RibbonBar.app"
resources="$app/Contents/Resources"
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
<key>CFBundleVersion</key><string>200</string>
<key>CFBundleShortVersionString</key><string>2.0.0</string>
<key>CFBundleIconFile</key><string>Ribbon.icns</string>
<key>LSMinimumSystemVersion</key><string>13.0</string>
<key>LSUIElement</key><true/>
<key>NSCalendarsFullAccessUsageDescription</key><string>Find available time and upcoming meeting links when you ask.</string>
<key>NSCalendarsUsageDescription</key><string>Find free time and meeting links on request.</string>
</dict></plist>
XML
cp studio.html studio-tools.js default.json optional.json catalog.json "$resources/"
ditto gallery "$resources/gallery"
clang -arch arm64 -arch x86_64 -O2 -framework CoreMedia -framework Carbon -framework EventKit -framework AVKit -framework UniformTypeIdentifiers -framework CoreAudio -framework AVFoundation -framework WebKit -framework QuartzCore -fobjc-arc -framework Cocoa -framework IOKit main.m -o "$app/Contents/MacOS/RibbonBar"
codesign --force -s - "$app"
codesign --verify --strict --deep "$app"
