#!/bin/bash
# SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
# SPDX-License-Identifier: MIT
#
# Finish making Deskflow.app self-contained after macdeployqt.
#
# With a Qt that links its frameworks by @rpath (e.g. Homebrew), macdeployqt misses
# transitive framework dependencies (QtDBus, QtSvg, ...), leaves deskflow-core pointing at
# the Qt install, and keeps the Qt lib dir as the GUI's rpath. The app then only runs while
# that Qt install is present, or fails at launch with "Library not loaded".
#
# Usage: bundle-deps.sh <path/to/Deskflow.app> <qt-lib-dir> [codesign-identity] [keychain]
#
# The identity defaults to "-" (ad-hoc). macOS ties privacy grants such as Accessibility to
# an ad-hoc binary's exact hash, so every rebuild loses them. Signing with a stable identity
# (even a self-signed code-signing certificate) keeps the grants across rebuilds.
# If a keychain is given, it is unlocked with $MACOS_CODESIGN_KEYCHAIN_PASSWORD (default
# empty) and searched for the identity; a dedicated keychain avoids the login keychain's
# password prompt, which fails in non-interactive builds with errSecInternalComponent.

set -euo pipefail

APP_BUNDLE="$1"
QT_LIB="$2"
IDENTITY="${3:--}"
KEYCHAIN="${4:-}"
SIGN_ARGS=(--force -s "$IDENTITY")
if [ -n "$KEYCHAIN" ] && [ "$IDENTITY" != "-" ]; then
  security unlock-keychain -p "${MACOS_CODESIGN_KEYCHAIN_PASSWORD:-}" "$KEYCHAIN"
  SIGN_ARGS+=(--keychain "$KEYCHAIN")
fi
APP="$APP_BUNDLE/Contents"
FW="$APP/Frameworks"
mkdir -p "$FW"

macho_files() {
  find "$APP" -type f -print0
}

# Absolute references that point outside the system and outside the bundle.
foreign_refs() {
  otool -L "$1" 2>/dev/null | tail -n +2 | awk '{print $1}' |
    grep -v -E '^(@|/System/|/usr/lib/)' || true
}

# 1. Copy any @rpath Qt framework that something in the bundle needs but isn't there.
for _ in 1 2 3 4 5 6 7 8; do
  missing=$(macho_files | xargs -0 otool -L 2>/dev/null |
    grep -oE '@rpath/Qt[A-Za-z0-9]+\.framework' | sort -u | sed 's#@rpath/##' |
    while read -r fw; do [ -d "$FW/$fw" ] || echo "$fw"; done)
  [ -z "$missing" ] && break
  for fw in $missing; do
    echo "bundle-deps: adding $fw"
    ditto "$QT_LIB/$fw" "$FW/$fw"
    rm -rf "$FW/$fw/Headers" "$FW/$fw/Versions/A/Headers"
    chmod -R u+w "$FW/$fw"
  done
done

# 2. Rewrite absolute references: Qt frameworks to @rpath, other dylibs copied in.
for _ in 1 2 3 4 5 6 7 8; do
  changed=0
  while IFS= read -r -d '' f; do
    own_id=$(otool -D "$f" 2>/dev/null | tail -n +2 | head -1)
    for ref in $(foreign_refs "$f"); do
      [ "$ref" = "$own_id" ] && continue
      case "$ref" in
        */Qt*.framework/*)
          new=$(echo "$ref" | sed -E 's#.*/(Qt[^/]+\.framework/.*)#@rpath/\1#')
          ;;
        *.dylib)
          name=$(basename "$ref")
          if [ ! -f "$FW/$name" ]; then
            echo "bundle-deps: adding $name"
            cp -L "$ref" "$FW/$name"
            chmod u+w "$FW/$name"
            install_name_tool -id "@rpath/$name" "$FW/$name" 2>/dev/null
          fi
          new="@rpath/$name"
          ;;
        *) continue ;;
      esac
      chmod u+w "$f"
      install_name_tool -change "$ref" "$new" "$f" 2>/dev/null
      changed=1
    done
  done < <(macho_files)
  [ $changed = 0 ] && break
done

# 3. Executables look in the bundle, not the Qt install.
for exe in "$APP"/MacOS/*; do
  rpaths=$(otool -l "$exe" | awk '/LC_RPATH/{getline; getline; print $2}')
  for rp in $rpaths; do
    case "$rp" in
      @*) ;;
      *) install_name_tool -delete_rpath "$rp" "$exe" 2>/dev/null ;;
    esac
  done
  if ! echo "$rpaths" | grep -q -E '^@(executable|loader)_path/\.\./Frameworks$'; then
    install_name_tool -add_rpath @executable_path/../Frameworks "$exe" 2>/dev/null
  fi
done

# Sign nested code, then deskflow-core under the app's identifier: launchd runs it directly
# and macOS checks its privacy grants against the app's entry, so it must satisfy the app's
# designated requirement. Then reseal the bundle.
BUNDLE_ID=$(/usr/libexec/PlistBuddy -c 'Print :CFBundleIdentifier' "$APP/Info.plist")
codesign "${SIGN_ARGS[@]}" --deep "$APP_BUNDLE"
for core in "$APP"/MacOS/deskflow-core; do
  [ -f "$core" ] && codesign "${SIGN_ARGS[@]}" -i "$BUNDLE_ID" "$core"
done
codesign "${SIGN_ARGS[@]}" "$APP_BUNDLE"
codesign -v "$APP_BUNDLE"
echo "bundle-deps: done"
