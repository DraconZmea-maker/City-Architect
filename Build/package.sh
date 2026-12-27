#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT
app="$out/Payload/CityArchitect.app"
mkdir -p "$app" dist
python3 Tests/unicode.py
sw_vers -productVersion
uname -m
xcodebuild -version
xcrun --sdk macosx clang++ -std=c++17 -O2 -Wall Tests/world.cpp -o "$out/test"
"$out/test"
xcrun --sdk macosx clang++ -std=c++17 -O2 -Wall Tests/terrain.cpp -o "$out/terrain"
"$out/terrain"
xcrun --sdk macosx clang++ -std=c++17 -O2 -Wall Tests/stability.cpp -o "$out/stability"
"$out/stability"
xcrun --sdk macosx clang++ -std=c++17 -O2 -Wall Tests/flow19.cpp -o "$out/flow19"
"$out/flow19"
sdk="$(xcrun --sdk iphoneos --show-sdk-path)"
xcrun --sdk iphoneos clang++ -isysroot "$sdk" -target arm64-apple-ios16.0 -std=c++17 -fobjc-arc -O3 -Wall \
    -framework AVFoundation -framework Foundation -framework Metal -framework MetalKit -framework UIKit -framework QuartzCore \
    -framework CoreGraphics -Wl,-no_adhoc_codesign iOS/Main.mm -o "$app/CityArchitect"
if ! xcrun --sdk iphoneos metal --version >/dev/null 2>&1; then
    xcodebuild -downloadComponent MetalToolchain
fi
xcrun --sdk iphoneos metal -std=metal3.0 -mios-version-min=16.0 -c iOS/Landscape.metal -o "$out/map.air"
xcrun --sdk iphoneos metallib "$out/map.air" -o "$app/default.metallib"
xcrun --sdk macosx clang++ -std=c++17 -O3 Build/SurfaceMaterial.cpp -o "$out/material"
"$out/material" "$app/Mineral.bin"
test "$(wc -c < "$app/Mineral.bin")" -eq 89478484
cp iOS/Info.plist "$app/"
plutil -lint "$app/Info.plist"
sips -z 120 120 iOS/Icon.png --out "$app/Icon60@2x.png" >/dev/null
sips -z 180 180 iOS/Icon.png --out "$app/Icon60@3x.png" >/dev/null
xcrun lipo "$app/CityArchitect" -verify_arch arm64
test -s "$app/default.metallib"
test -x "$app/CityArchitect"
ipa="$PWD/dist/City-Architect-0.21-unsigned.ipa"
(cd "$out" && zip -q -r build.ipa Payload)
mv "$out/build.ipa" "$ipa"
unzip -t "$ipa"
shasum -a 256 "$ipa"
