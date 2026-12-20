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
    echo "Makes Weld-<Version>-x86_64.AppImage.  This must be run on the oldest"
    echo "supported Ubuntu LTS (22.04), linuxdeployqt will not run on a newer"
    echo "one.  Download linuxdeployqt into this directory first:"
    echo "    https://github.com/probonopd/linuxdeployqt/releases"
    exit 1
fi

set -e

export VERSION=$1
Exe=$(realpath "$2")/weld
cd "$(dirname "$0")"

Template=../LinuxInstaller/Debian.template
Icons=../src/UI/QT/Icons/weld
Hicolor=Weld/usr/share/icons/hicolor

rm -rf Weld
mkdir -p Weld/usr/bin Weld/usr/share/applications Weld/usr/share/doc/weld
mkdir -p $Hicolor/256x256/apps $Hicolor/scalable/apps

objcopy --strip-debug --strip-unneeded "$Exe" Weld/usr/bin/weld
chmod 755 Weld/usr/bin/weld
cp $Template/usr/share/applications/weld.desktop Weld/usr/share/applications
cp $Template/usr/share/doc/weld/copyright Weld/usr/share/doc/weld
cp $Icons/weld_256.png $Hicolor/256x256/apps/weld.png
cp $Icons/weld.svg $Hicolor/scalable/apps/weld.svg

./linuxdeployqt-continuous-x86_64.AppImage \
        Weld/usr/share/applications/weld.desktop \
        -qmake=/usr/lib/qt6/bin/qmake6 -appimage
