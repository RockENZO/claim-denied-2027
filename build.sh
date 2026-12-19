#!/bin/bash
set -eu
cd "$(dirname "$0")"
app="Claim Denied 2027 - Rooftop.app"
mkdir -p "$app/Contents/MacOS" .build
xcrun clang++ -std=c++17 -fobjc-arc -O2 -Wno-deprecated-declarations -framework GameController -framework Cocoa -framework SceneKit -framework Metal -framework QuartzCore -framework AVFoundation Mac/main.mm -o "$app/Contents/MacOS/Claims"
cat > "$app/Contents/Info.plist" <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<plist version="1.0"><dict>
<key>CFBundleExecutable</key><string>Claims</string>
<key>CFBundleIdentifier</key><string>games.rockenzo.claimdenied.roof</string>
<key>CFBundleName</key><string>Claim Denied 2027</string>
<key>CFBundlePackageType</key><string>APPL</string>
<key>CFBundleVersion</key><string>1</string>
<key>NSHighResolutionCapable</key><true/>
</dict></plist>
PLIST
mkdir -p "$app/Contents/Resources"
cp Assets/Runner.glb Assets/Cast/*.glb "$app/Contents/Resources/"
cp Assets/Rooftop/*.jpg "$app/Contents/Resources/"
cp Assets/Canyon/*.jpg "$app/Contents/Resources/"
cp Assets/Show/*.jpg Assets/Show/*.png "$app/Contents/Resources/"
cp Assets/Scenery/*.mesh Assets/Scenery/*.jpg "$app/Contents/Resources/"
mkdir -p "$app/Contents/Resources/Booth"
cp Assets/Booth/*.wav "$app/Contents/Resources/Booth/"
codesign --force --sign - "$app"
