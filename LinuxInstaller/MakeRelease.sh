#!/bin/bash
if [ $# -ne 2 ]; then
    echo "Usage:"
    echo "    MakeRelease.sh <Version> <PathToExe>"
    echo "Example:"
    echo "    MakeRelease.sh 1.0.0.0 ../Project"
    echo "Note: Version number should be ww.xx.yy.zz"
    echo "WHERE:"
    echo "  ww -- Major"
    echo "  xx -- Minor"
    echo "  yy -- Rev"
    echo "  zz -- Patch"
    echo
    echo "Makes weld_<Version>-1_amd64.deb for the version of Ubuntu / Debian"
    echo "this is run on (the library dependencies come from the installed Qt)."
    echo "Needs: binutils dpkg-dev fakeroot gzip"
    exit 1
fi

set -e

Version=$1
Exe=$(realpath "$2")/weld
cd "$(dirname "$0")"

Icons=../src/UI/QT/Icons/weld
Pkg=build/weld_$Version-1_amd64
Doc=$Pkg/usr/share/doc/weld
Man=$Pkg/usr/share/man/man1

rm -rf build
mkdir -p build
cp -r Debian.template "$Pkg"
mkdir -p "$Pkg/usr/bin" "$Man"

objcopy --strip-debug --strip-unneeded "$Exe" "$Pkg/usr/bin/weld"

for Size in 16 24 32 48 64 128 256; do
    IconDir=$Pkg/usr/share/icons/hicolor/${Size}x${Size}/apps
    mkdir -p "$IconDir"
    cp "$Icons/weld_$Size.png" "$IconDir/weld.png"
done
mkdir -p "$Pkg/usr/share/icons/hicolor/scalable/apps"
cp "$Icons/weld.svg" "$Pkg/usr/share/icons/hicolor/scalable/apps/weld.svg"

gzip -9 -c -n ../manpages/weld.1 > "$Man/weld.1.gz"
gzip -9 -c -n > "$Doc/changelog.Debian.gz" <<EOF
weld ($Version-1) unstable; urgency=low

  * Release $Version

 -- Paul Hutchinson <paul@weldmerge.org>  $(date -R)
EOF

# Work out what library packages (and versions) the program needs.
# dpkg-shlibdeps wants a source package so give it a dummy one.
mkdir -p build/shlibs/debian
printf 'Source: weld\n\nPackage: weld\nArchitecture: amd64\n' \
        > build/shlibs/debian/control
Depends=$(cd build/shlibs; dpkg-shlibdeps -O \
        "../../$Pkg/usr/bin/weld" | sed -n 's/^shlibs:Depends=//p')
if [ -z "$Depends" ]; then
    echo "Could not work out the library dependencies"
    exit 1
fi
sed -i -e "s/@VERSION@/$Version/" -e "s/@DEPENDS@/$Depends/" \
        "$Pkg/DEBIAN/control"

find "$Pkg" -type d -exec chmod 0755 {} +
find "$Pkg" -type f -exec chmod 0644 {} +
chmod 0755 "$Pkg/usr/bin/weld"

fakeroot dpkg-deb --build "$Pkg" .
