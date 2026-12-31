#!/bin/sh
# Build "Aaja.app", a menu-bar app that shows today's Bikram Sambat date and Nepal Time.
set -eu
cd "$(dirname "$0")"
export PATH="$HOME/.blood/bin:$PATH"

APP="build/Aaja.app"
blood build nepali_date.main -o build/aaja
mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Resources"
cp build/aaja "$APP/Contents/MacOS/aaja"

if [ -f "assets/icon.png" ]; then
    if [ ! -f "assets/Aaja.icns" ] || [ "assets/icon.png" -nt "assets/Aaja.icns" ]; then
        ICONSET="build/Aaja.iconset"
        rm -rf "$ICONSET"
        mkdir -p "$ICONSET"
        sips -z 16 16     assets/icon.png --out "$ICONSET/icon_16x16.png"      >/dev/null
        sips -z 32 32     assets/icon.png --out "$ICONSET/icon_16x16@2x.png"   >/dev/null
        sips -z 32 32     assets/icon.png --out "$ICONSET/icon_32x32.png"      >/dev/null
        sips -z 64 64     assets/icon.png --out "$ICONSET/icon_32x32@2x.png"   >/dev/null
        sips -z 128 128   assets/icon.png --out "$ICONSET/icon_128x128.png"    >/dev/null
        sips -z 256 256   assets/icon.png --out "$ICONSET/icon_128x128@2x.png" >/dev/null
        sips -z 256 256   assets/icon.png --out "$ICONSET/icon_256x256.png"    >/dev/null
        sips -z 512 512   assets/icon.png --out "$ICONSET/icon_256x256@2x.png" >/dev/null
        sips -z 512 512   assets/icon.png --out "$ICONSET/icon_512x512.png"    >/dev/null
        sips -z 1024 1024 assets/icon.png --out "$ICONSET/icon_512x512@2x.png" >/dev/null
        iconutil -c icns "$ICONSET" -o assets/Aaja.icns
        rm -rf "$ICONSET"
    fi
fi
if [ -f "assets/Aaja.icns" ]; then
    cp assets/Aaja.icns "$APP/Contents/Resources/Aaja.icns"
fi

cat > "$APP/Contents/Info.plist" <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>CFBundleName</key>
    <string>Aaja</string>
    <key>CFBundleDisplayName</key>
    <string>Aaja</string>
    <key>CFBundleIdentifier</key>
    <string>dev.aaja.app</string>
    <key>CFBundleExecutable</key>
    <string>aaja</string>
    <key>CFBundleIconFile</key>
    <string>Aaja</string>
    <key>CFBundlePackageType</key>
    <string>APPL</string>
    <key>CFBundleShortVersionString</key>
    <string>0.1.4</string>
    <key>LSUIElement</key>
    <true/>
    <key>LSMinimumSystemVersion</key>
    <string>15.0</string>
    <key>NSHighResolutionCapable</key>
    <true/>
</dict>
</plist>
PLIST

codesign --force --deep --sign - "$APP" >/dev/null

echo "Built $APP — run: open \"$APP\""
