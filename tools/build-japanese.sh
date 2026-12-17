#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
THEOS=${THEOS:-$HOME/theos}
SDK=${SDK:-$THEOS/sdks/iPhoneOS5.1.sdk}
# arm64 needs the iOS 7.0 SDK (from Xcode 5.0.2). Build each slice separately
# so the armv7 slice keeps linking against the iOS 5.1 SDK, then join them.
SDK64=${SDK64:-$THEOS/sdks/iPhoneOS7.0.sdk}
BIN="$THEOS/toolchain/linux/iphone/bin"
mkdir -p build
cc -std=c99 -Wall -Wextra -Werror -fsanitize=address,undefined -g tests/test_japanese.c -o build/test-japanese
build/test-japanese
for name in Weather Stocks; do
    flags=()
    if [ "$name" = Weather ]; then flags=(-DAX_JAPANESE_WEATHER); fi
    "$BIN/clang" -target armv7-apple-ios5.0 -isysroot "$SDK" -fblocks -O2 -Wall "${flags[@]}" \
        -dynamiclib -framework Foundation \
        -install_name "$name.dylib" -o "build/$name.armv7.dylib" \
        src/AXDistributionBridge.m
    "$BIN/clang" -target arm64-apple-ios7.0 -isysroot "$SDK64" -fblocks -O2 -Wall "${flags[@]}" \
        -dynamiclib -framework Foundation \
        -install_name "$name.dylib" -o "build/$name.arm64.dylib" \
        src/AXDistributionBridge.m
    "$BIN/lipo" -create "build/$name.armv7.dylib" "build/$name.arm64.dylib" -output "build/$name.dylib"
    "$BIN/ldid" -S "build/$name.dylib"
done
"$BIN/clang" -target armv7-apple-ios5.0 -isysroot "$SDK" -fblocks -O2 -framework Foundation \
    -o build/device-smoke tests/device-smoke.m
"$BIN/ldid" -S build/device-smoke
"$BIN/clang" -target armv7-apple-ios5.0 -isysroot "$SDK" -fblocks -O2 -framework Foundation \
    -o build/test-text-guard tests/test-text-guard.m
"$BIN/ldid" -S build/test-text-guard
