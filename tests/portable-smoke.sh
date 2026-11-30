#!/bin/sh
# Build the checked-in Autotools outputs and render an offline fixed scene.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
scratch=$(mktemp -d "${TMPDIR:-/tmp}/xplanet-portable.XXXXXX")
trap 'rm -rf "$scratch"' EXIT
trap 'exit 1' HUP INT TERM
export LC_ALL=C
mkdir "$scratch/source" "$scratch/build" "$scratch/home"
# Work from a committed source snapshot so no maintainer files or local
# changes are regenerated in the caller's checkout.
git -C "$root" archive HEAD >"$scratch/source.tar"
tar -xf "$scratch/source.tar" -C "$scratch/source"
src="$scratch/source"

case ${1:-headless} in
    headless) spice=--without-cspice ;;
    cspice) spice=--with-cspice ;;
    *) echo "usage: $0 [headless|cspice]" >&2; exit 2 ;;
esac
if [ "$(uname -s)" = Darwin ]; then
    packages='freetype giflib jpeg-turbo libpng libtiff'
    if [ "$spice" = --with-cspice ]; then packages="$packages cspice"; fi
    for package in $packages; do
        prefix=$(brew --prefix "$package")
        CPPFLAGS="${CPPFLAGS:-} -I$prefix/include"
        LDFLAGS="${LDFLAGS:-} -L$prefix/lib"
        PKG_CONFIG_PATH="$prefix/lib/pkgconfig:${PKG_CONFIG_PATH:-}"
    done
    export CPPFLAGS LDFLAGS PKG_CONFIG_PATH
fi
# Resolve timestamp ties consistently without changing shipped content.
touch "$src/aclocal.m4"
touch "$src/configure" "$src/config.h.in" "$src/Makefile.in"
find "$src/src" -type f -name Makefile.in -exec touch {} +

cd "$scratch/build"
"$src/configure" --disable-dependency-tracking --without-x --without-aqua \
    --without-pango --without-pnm "$spice" --with-png
make -j "${JOBS:-2}"
src/xplanet -version >features.txt
cat features.txt
for feature in PNG FreeType; do
    grep -Eiq "^[[:space:]]+$feature([[:space:]]|$)" features.txt
done
if [ "$spice" = --with-cspice ]; then
    grep -Eq '^[[:space:]]+CSPICE_' features.txt
fi
HOME="$scratch/home" src/xplanet -searchdir "$src/xplanet" \
    -target earth -projection rectangular -latitude 0 -longitude 0 \
    -date 20260320.120000 -geometry 240x160 -num_times 1 -output scene.png
test "$(od -An -tx1 -N8 scene.png | tr -d '[:space:]')" = 89504e470d0a1a0a
make dist
archive=$(printf '%s\n' xplanet-*.tar.gz)
tar -tzf "$archive" >archive.txt
grep -Eq '^[^/]+/src/libsgp4sdp4/1_COPYING$' archive.txt
grep -Eq '^[^/]+/src/libsgp4sdp4/2_README$' archive.txt
