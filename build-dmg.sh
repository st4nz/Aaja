#!/bin/sh
# Package build/Aaja.app into a drag-and-drop compressed disk image: build/Aaja.dmg
set -eu
cd "$(dirname "$0")"

./build-app.sh

STAGING="build/dmg-staging"
DMG="build/Aaja.dmg"
rm -rf "$STAGING" "$DMG"
mkdir -p "$STAGING"
cp -R "build/Aaja.app" "$STAGING/Aaja.app"
ln -s /Applications "$STAGING/Applications"

hdiutil create -volname "Aaja" -srcfolder "$STAGING" -ov -format UDZO -imagekey zlib-level=9 "$DMG" >/dev/null
rm -rf "$STAGING"

echo "Built $DMG ($(du -h "$DMG" | cut -f1))"
