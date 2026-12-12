#!/bin/bash
# Build the macOS installer (.pkg) and a .dmg from the built plugin bundles.   macOS only.
#   build_pkg.sh <cmake build dir> <version> <output dir>
# Optional signing / notarization (needs a paid Apple Developer account), via environment variables:
#   APP_SIGN_ID="Developer ID Application: Name (TEAMID)"   -> signs the plugin bundles (hardened runtime)
#   PKG_SIGN_ID="Developer ID Installer: Name (TEAMID)"     -> signs the installer
#   NOTARY_PROFILE="profile"  (xcrun notarytool store-credentials)  or  APPLE_ID + APPLE_TEAM_ID + APPLE_APP_PASSWORD -> notarizes and staples
# Without them the plugins are ad-hoc signed and the installer is unsigned (macOS will ask you to right-click > Open).
set -euo pipefail
BUILD="$1"; VER="$2"; OUT="$3"
HERE="$(cd "$(dirname "$0")" && pwd)"
NAME="Dr Octavus Deep Freeze"
AU="$(find "$BUILD" -name "$NAME.component" -maxdepth 6 | head -1)"
VST3="$(find "$BUILD" -name "$NAME.vst3" -maxdepth 6 | head -1)"
[ -d "$AU" ] && [ -d "$VST3" ] || { echo "plugin bundles not found under $BUILD"; exit 1; }
STAGE="$(mktemp -d)"; mkdir -p "$STAGE/au" "$STAGE/vst3" "$OUT"
cp -R "$AU" "$STAGE/au/"; cp -R "$VST3" "$STAGE/vst3/"
if [ -n "${APP_SIGN_ID:-}" ]; then
  for b in "$STAGE/au/$NAME.component" "$STAGE/vst3/$NAME.vst3"; do codesign --force --deep --options runtime --timestamp -s "$APP_SIGN_ID" "$b"; done
else
  for b in "$STAGE/au/$NAME.component" "$STAGE/vst3/$NAME.vst3"; do codesign --force --deep -s - "$b"; done
fi
pkgbuild --root "$STAGE/au"   --install-location /Library/Audio/Plug-Ins/Components --identifier com.big1990.droctavusdeepfreeze.au   --version "$VER" --scripts "$HERE/scripts" "$STAGE/au.pkg"
pkgbuild --root "$STAGE/vst3" --install-location /Library/Audio/Plug-Ins/VST3       --identifier com.big1990.droctavusdeepfreeze.vst3 --version "$VER" "$STAGE/vst3.pkg"
sed "s/@VERSION@/$VER/g" "$HERE/distribution.xml" > "$STAGE/distribution.xml"
PKG="$OUT/Dr-Octavus-Deep-Freeze-$VER.pkg"
SIGNARGS=""; [ -n "${PKG_SIGN_ID:-}" ] && SIGNARGS="--sign"
if [ -n "$SIGNARGS" ]; then
  productbuild --distribution "$STAGE/distribution.xml" --resources "$HERE/resources" --package-path "$STAGE" --sign "$PKG_SIGN_ID" "$PKG"
else
  productbuild --distribution "$STAGE/distribution.xml" --resources "$HERE/resources" --package-path "$STAGE" "$PKG"
fi
if [ -n "${NOTARY_PROFILE:-}" ] || [ -n "${APPLE_ID:-}" ]; then
  if [ -n "${NOTARY_PROFILE:-}" ]; then xcrun notarytool submit "$PKG" --keychain-profile "$NOTARY_PROFILE" --wait
  else xcrun notarytool submit "$PKG" --apple-id "$APPLE_ID" --team-id "$APPLE_TEAM_ID" --password "$APPLE_APP_PASSWORD" --wait; fi
  xcrun stapler staple "$PKG"
fi
DMGDIR="$(mktemp -d)"; cp "$PKG" "$DMGDIR/"
hdiutil create -volname "Dr. Octavus Deep Freeze $VER" -srcfolder "$DMGDIR" -ov -format UDZO "$OUT/Dr-Octavus-Deep-Freeze-$VER.dmg"
echo "built: $OUT"; ls -la "$OUT"
