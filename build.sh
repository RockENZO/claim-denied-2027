#!/bin/bash
set -eu
cd "$(dirname "$0")"
app="Claim Denied 2027.app"
mkdir -p "$app/Contents/MacOS" .build
xcrun swiftc -O -swift-version 6 -module-cache-path .build/modules Sources/*.swift -o "$app/Contents/MacOS/Claims"
cat > "$app/Contents/Info.plist" <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<plist version="1.0"><dict>
<key>CFBundleExecutable</key><string>Claims</string>
<key>CFBundleIdentifier</key><string>games.rockenzo.claimdenied</string>
<key>CFBundleName</key><string>Claim Denied 2027</string>
<key>CFBundlePackageType</key><string>APPL</string>
<key>CFBundleVersion</key><string>1</string>
<key>NSHighResolutionCapable</key><true/>
</dict></plist>
PLIST
codesign --force --sign - "$app"
