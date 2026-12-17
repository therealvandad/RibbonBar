set -eu
app="$PWD/build/RibbonBar.app"
mkdir -p "$app/Contents/MacOS"
cat > "$app/Contents/Info.plist" <<'XML'
<?xml version="1.0" encoding="UTF-8"?>
<plist version="1.0"><dict>
<key>CFBundleExecutable</key><string>RibbonBar</string>
<key>CFBundleIdentifier</key><string>local.ribbonbar.RibbonBar</string>
<key>CFBundleName</key><string>RibbonBar</string>
<key>CFBundlePackageType</key><string>APPL</string>
<key>LSUIElement</key><true/>
</dict></plist>
XML
clang -O2 -framework CoreAudio -framework AVFoundation -framework WebKit -framework QuartzCore -fobjc-arc -framework Cocoa -framework IOKit main.m -o "$app/Contents/MacOS/RibbonBar"
codesign --force -s - "$app"
