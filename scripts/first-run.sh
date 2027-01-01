#!/bin/bash
# Runs a check as if the game had just been installed: macOS keeps finished shaders per app identity, so a copy under a fresh
# identity has none. Use it with --pace beat to catch stalls that vanish the second time. Usage: scripts/first-run.sh <arguments>
set -eu
cd "$(dirname "$0")/.."
room=$(mktemp -d "${TMPDIR:-/tmp}/claims-first-run.XXXXXX")
mkdir "$room/.build"
cp -cR "Claim Denied 2027 - Rooftop.app" "$room/Claims.app"
plutil -replace CFBundleIdentifier -string "games.rockenzo.firstrun.$(basename "$room" | tr -dc 'A-Za-z0-9')" "$room/Claims.app/Contents/Info.plist"
codesign --force --sign - "$room/Claims.app" 2>/dev/null
cd "$room"
echo "running in $room"
PACE_TRACE=1 CFFIXED_USER_HOME="$room" ./Claims.app/Contents/MacOS/Claims "$@"
