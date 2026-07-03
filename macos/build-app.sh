#!/usr/bin/env bash
# Builds the macOS app: dist/WorkingCat.app and dist/WorkingCat-macOS.zip.
# Universal (arm64 + x86_64) when full Xcode is installed, native otherwise.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
. "$ROOT/tools/staging.sh"

build() {
    swift build -c release --package-path "$SRC" --scratch-path "$SCRATCH" --product WorkingCat "$@"
}

if build --arch arm64 --arch x86_64 >/dev/null 2>&1; then
    BIN="$(build --arch arm64 --arch x86_64 --show-bin-path)/WorkingCat"
else
    echo "Universal build is not available here (it needs full Xcode); building for $(uname -m) only."
    build
    BIN="$(build --show-bin-path)/WorkingCat"
fi

# Assemble and sign in the temporary folder (codesign dislikes exFAT metadata files).
STAGE="$WORK/app"
APP="$STAGE/WorkingCat.app"
rm -rf "$STAGE"
mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Resources"
cp "$BIN" "$APP/Contents/MacOS/WorkingCat"
cp "$SRC/macos/Info.plist" "$APP/Contents/Info.plist"
cp "$SRC/assets/AppIcon.icns" "$APP/Contents/Resources/AppIcon.icns"
codesign --force --sign - --timestamp=none "$APP"
(cd "$STAGE" && ditto -c -k --keepParent WorkingCat.app WorkingCat-macOS.zip)

DIST="${DIST:-$ROOT/dist}"
mkdir -p "$DIST"
rm -rf "$DIST/WorkingCat.app"
cp "$STAGE/WorkingCat-macOS.zip" "$DIST/"
ditto -x -k "$DIST/WorkingCat-macOS.zip" "$DIST"
echo "Built $DIST/WorkingCat.app and $DIST/WorkingCat-macOS.zip"
if ! codesign --verify "$DIST/WorkingCat.app" 2>/dev/null; then
    echo "Note: $DIST is on a drive that adds metadata files (exFAT/FAT), which breaks the"
    echo "app's signature seal. Unzip WorkingCat-macOS.zip into /Applications to use it."
fi
