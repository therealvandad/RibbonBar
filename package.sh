#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
export MACOSX_DEPLOYMENT_TARGET=13.0
bash build.sh
bash test.sh
stage=$(mktemp -d "$PWD/build/package.XXXXXX")
pkg="$stage/Install RibbonBar.app"
mkdir -p "$pkg/Contents/"{MacOS,Helpers,Resources}
ditto build/RibbonBar.app "$pkg/Contents/Helpers/RibbonBar.app"
cp build/RibbonBar.app/Contents/Resources/Ribbon.icns "$pkg/Contents/Resources/"
cat > "$pkg/Contents/Info.plist" <<'XML'
<?xml version="1.0" encoding="UTF-8"?>
<plist version="1.0"><dict>
<key>CFBundleExecutable</key><string>Installer</string>
<key>CFBundleIdentifier</key><string>local.ribbonbar.Setup</string>
<key>CFBundleName</key><string>Install RibbonBar</string>
<key>CFBundlePackageType</key><string>APPL</string>
<key>CFBundleVersion</key><string>200</string>
<key>CFBundleShortVersionString</key><string>2.0.0</string>
<key>CFBundleIconFile</key><string>Ribbon.icns</string>
<key>LSMinimumSystemVersion</key><string>13.0</string>
</dict></plist>
XML
clang -arch arm64 -arch x86_64 -fobjc-arc -framework Cocoa Installer.m -o "$pkg/Contents/MacOS/Installer"
codesign --force -s - "$pkg"
codesign --verify --deep --strict "$pkg"
printf '%s\n' 'Open Install RibbonBar. Requires macOS 13 or later and a physical Touch Bar.' 'This build is ad-hoc signed and not notarized. macOS may block it.' 'Source and build instructions: https://github.com/therealvandad/RibbonBar' > "$stage/Read me.txt"
cp Try.html "$stage/Try RibbonBar.html"
hdiutil create -ov -quiet -fs HFS+ -volname "RibbonBar 2.0" -srcfolder "$stage" -format UDZO build/RibbonBar-2.0.0.dmg
hdiutil verify build/RibbonBar-2.0.0.dmg
(cd build && shasum -a 256 RibbonBar-2.0.0.dmg > SHA256SUMS.txt)
