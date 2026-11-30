#!/usr/bin/env bash
# A signed Lux Antiqua release made on this Windows computer, from Git Bash. (Holyland's tools/release_local.sh
# needs Linux and always builds the AppImage.)
#
#   bash tools-eu/make_release.sh X.Y.Z
#   RELEASE_SIGNING_KEY_FILE=<throwaway key> RELEASE_PUBLIC_KEY=<its public half> \
#       bash tools-eu/make_release.sh X.Y.Z --test
#
# Writes out/release-X.Y.Z/dist: the zip, the installer, SHA256SUMS and SHA256SUMS.sig, which are the four files
# of a GitHub release. It checks the sources, builds the packages, builds the game from the zip as a player's
# launcher does, then signs. It creates no tag, pushes nothing and uploads nothing: the release is drafted by hand
# on GitHub, whose tag GitHub makes when the draft is published. No delta files: the launcher downloads the whole
# file.
#
# It never installs the installer: that would update this computer's own Lux Antiqua (the same AppId).
#
# --test: for trying the script. Changes not committed or not pushed are accepted, nothing is asked of origin, and
# the files go to out/release-X.Y.Z-test. RELEASE_PUBLIC_KEY is honoured only here.
#
# Needs: git, cmake, curl and unzip; OpenSSL 3 (Git Bash has it); Python 3; Inno Setup 6 (on PATH, or installed
# for this user); the release key at $RELEASE_SIGNING_KEY_FILE
# (default ~/.config/holypal-release/release-signing-key.pem).
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"
# shellcheck disable=SC1091
. packaging/package.env

say() { echo; echo "==> $*"; }
fail() { echo "make_release.sh: $*" >&2; exit 1; }
usage() { fail "usage: bash tools-eu/make_release.sh MAJOR.MINOR.PATCH [--test]"; }

NEW="${1:-}"
TEST=0
case "${2:-}" in
"") ;;
--test) TEST=1 ;;
*) usage ;;
esac
[ $# -le 2 ] || usage
echo "$NEW" | grep -Eq '^[0-9]+\.[0-9]+\.[0-9]+$' || usage

say "checks"
case "$(uname -s)" in
MINGW* | MSYS*) ;;
*) fail "this script is for Git Bash on Windows" ;;
esac
for tool in git cmake curl unzip openssl cygpath sha256sum; do
    command -v "$tool" >/dev/null || fail "$tool is not on PATH"
done
openssl version | grep -q '^OpenSSL 3' || fail "OpenSSL 3 is needed"

if ! command -v iscc >/dev/null; then
    inno="$(cygpath -u "$LOCALAPPDATA")/Programs/Inno Setup 6"
    [ -f "$inno/ISCC.exe" ] || fail "no Inno Setup: not on PATH, nor in $inno"
    PATH="$PATH:$inno"
fi

# (on Windows `python3` may be the Microsoft Store's stand-in, which runs nothing)
PYTHON=""
for candidate in python3 python; do
    if "$candidate" -c 'import sys; sys.exit(sys.version_info[0] != 3)' >/dev/null 2>&1; then
        PYTHON="$(command -v "$candidate")"
        break
    fi
done
[ -n "$PYTHON" ] || fail "no Python 3"

KEY_FILE="${RELEASE_SIGNING_KEY_FILE:-$HOME/.config/holypal-release/release-signing-key.pem}"
[ -f "$KEY_FILE" ] || fail "no release key at $KEY_FILE"
[ "$TEST" = 1 ] || unset RELEASE_PUBLIC_KEY
# a release the installed launchers would refuse is found now, not after the build
project_key="$(tr -d ' \r\n' < deploy/release-key.pub)"
compiled_key="$(grep -o '0x[0-9a-f][0-9a-f]' launcher/release_key.h | sed 's/^0x//' | tr -d '\r\n')"
[ "$project_key" = "$compiled_key" ] || fail "deploy/release-key.pub and launcher/release_key.h differ"
public_key="$(tools/release_sign.sh public-key "$KEY_FILE" | tr -d ' \r\n')"
[ "$public_key" = "${RELEASE_PUBLIC_KEY:-$project_key}" ] ||
    fail "the key at $KEY_FILE is not the one whose public half is expected"

git submodule status | grep -q '^[-+U]' && fail "the submodules are not at their commits"
HEAD_COMMIT="$(git rev-parse HEAD)"
if [ "$TEST" = 0 ]; then
    # (untracked files are not in a release: packaging/payload.sh copies what git tracks)
    [ -z "$(git status --porcelain --untracked-files=no --ignore-submodules=dirty)" ] ||
        fail "the working tree has changes"
    # asked of origin itself, with no fetch: no reference here changes
    remote_main="$(git ls-remote origin refs/heads/main | cut -f1)"
    [ "$HEAD_COMMIT" = "$remote_main" ] || fail "HEAD is not origin's main: push it first"
    # origin's tags only: the tags in this checkout are Holyland's too
    remote_tags="$(git ls-remote --tags --refs origin 'v*')"
    newest="$(echo "$remote_tags" | sed -nE 's#.*refs/tags/v([0-9]+\.[0-9]+\.[0-9]+)$#\1#p' | sort -V | tail -1)"
    if [ -n "$newest" ]; then
        # the update check only tells players about a higher number
        [ "$NEW" != "$newest" ] && [ "$(printf '%s\n%s\n' "$newest" "$NEW" | sort -V | tail -1)" = "$NEW" ] ||
            fail "$NEW is not above the newest version on origin, $newest"
    fi
    WORK="$ROOT/out/release-$NEW"
else
    echo "TEST: the sources are taken as they are. These files are not to be published."
    WORK="$ROOT/out/release-$NEW-test"
fi
DIST="$WORK/dist"
BUILD="$WORK/work"

rm -rf "$WORK"
mkdir -p "$DIST" "$BUILD" "$WORK/shims"
printf '#!/bin/sh\nexec "%s" "$@"\n' "$PYTHON" > "$WORK/shims/python3"
chmod +x "$WORK/shims/python3"
PATH="$WORK/shims:$PATH"

say "the zip and the installer, version $NEW"
VERSION="$NEW" OUT="$BUILD" bash packaging/windows/build-windows.sh
ZIP="$NAME-$NEW-win-x64.zip"
SETUP="$NAME-$NEW-win-x64-setup.exe"
[ -f "$BUILD/$ZIP" ] || fail "no zip made"
[ -f "$BUILD/$SETUP" ] || fail "no installer made"
cp "$BUILD/$ZIP" "$BUILD/$SETUP" "$DIST/"

say "the zip, unpacked by Windows' tar.exe"
# (a folder with spaces in its name, as a player's may have)
INSTALL="$WORK/check/zip install"
mkdir -p "$INSTALL"
"$(cygpath -u "$SYSTEMROOT")/System32/tar.exe" -xf "$(cygpath -w "$DIST/$ZIP")" -C "$(cygpath -w "$INSTALL")"
for f in "$APP_ID.exe" SDL3.dll LICENSE.txt NOTICES.txt content/manifest.txt; do
    [ -f "$INSTALL/$f" ] || fail "the zip has no $f"
done
(cd "$INSTALL/content" && sha256sum --check --quiet --strict manifest.txt) ||
    fail "content/: files missing or not the manifest's (above)"
# (Git Bash's sha256sum marks a name " *", which leaves manifest.sh's "./" on it)
listed="$(sed -e 's/^[0-9a-f]\{64\} [ *]//' -e 's#^\./##' "$INSTALL/content/manifest.txt" | tr -d '\r' | LC_ALL=C sort)"
present="$(cd "$INSTALL/content" && find . -type f ! -path ./manifest.txt | sed 's#^\./##' | LC_ALL=C sort)"
[ "$listed" = "$present" ] || fail "content/ and its manifest do not list the same files"
# what must never be in a release: discs, keys, saves, imported text and Lux Antiqua's own notes and tools
# (the .chd files in tests/data are made-up ones)
unwanted="$(cd "$INSTALL" && find . -type f \( -iname '*.iso' -o -iname '*.chd' -o -iname '*.pem' \
    -o -iname '*.pack' -o -iname '*.kf4save' -o -iname '*.kf4gs' -o -path '*/docs-eu/*' -o -path '*/tools-eu/*' \) \
    ! -path './content/src/tests/data/*')"
[ -z "$unwanted" ] || fail "files that must not be in a release:"$'\n'"$unwanted"
echo "ok: $(echo "$listed" | wc -l) files as the manifest lists them"

say "a player's build from it"
PLAYER="$WORK/check/player data"
mkdir -p "$PLAYER"
# only Windows' own folders on PATH: the build must use the package's tools alone
windows="$(cygpath -u "$SYSTEMROOT")"
env PATH="$windows/System32:$windows" KF4_DATA_DIR="$(cygpath -w "$PLAYER")" KF4_UPDATE_CHECK=0 \
    "$INSTALL/$APP_ID.exe" --build-only ||
    { tail -n 60 "$PLAYER/build.log" || true; fail "the player's build failed"; }
ls "$PLAYER"/builds/*/kf4.exe >/dev/null || fail "the build made no kf4.exe"
echo "ok: the zip builds the game"

say "checksums, signed"
(cd "$DIST" && sha256sum -- "$ZIP" "$SETUP" > SHA256SUMS)
RELEASE_SIGNING_KEY="$(cat "$KEY_FILE")" tools/release_sign.sh sign "$DIST/SHA256SUMS"
(cd "$DIST" && sha256sum --check --quiet --strict SHA256SUMS) || fail "SHA256SUMS does not match the files"
cat "$DIST/SHA256SUMS"

# (the checks' unpacked copy and build are large and no longer needed)
rm -rf "$WORK/check" "$BUILD" "$WORK/shims"
ls -l "$DIST"

echo
if [ "$TEST" = 1 ]; then
    echo "TEST finished. Do not publish these files: $(cygpath -w "$DIST")"
    exit 0
fi
cat <<EOF
Version $NEW is ready in $(cygpath -w "$DIST")

Not done by this script: installing the installer and playing. Do both before publishing.

On GitHub, Releases > Draft a new release:
  1. Tag: v$NEW (created when the release is published). Do not make or push it from this computer.
  2. Target: the commit $HEAD_COMMIT
  3. Attach the four files in the folder above, and no others.
  4. Save the draft and check it. Publish it as a full release, not a pre-release: the launcher sees only
     the latest full release.
EOF
