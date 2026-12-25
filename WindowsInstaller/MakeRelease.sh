#!/bin/bash
if [ $# -ne 2 ]; then
    echo "Usage (from Git Bash):"
    echo "    MakeRelease.sh <Version> <PathToExe>"
    echo "Example:"
    echo "    MakeRelease.sh 1.0.0.0 ../Project/Win/build-win32"
    echo "Note: Version number should be ww.xx.yy.zz"
    echo "WHERE:"
    echo "  ww -- Major"
    echo "  xx -- Minor"
    echo "  yy -- Rev"
    echo "  zz -- Patch"
    echo
    echo "Makes Installer/WeldSetup_<Version>.exe and"
    echo "WeldPortable_<Version>.zip."
    echo
    echo "This is for the native Win32 version of Weld (Project/Win/Makefile)."
    echo "It doesn't need any DLLs other than the ones that come with Windows."
    echo "Needs: Inno Setup 6 and 7-Zip"
    exit 1
fi

set -e

export RELEASE_VER=$1
ExeDir=$(realpath "$2")
cd "$(dirname "$0")"

# These can be set to use ones installed somewhere else
ISCC=${ISCC:-/c/Program Files (x86)/Inno Setup 6/ISCC.exe}
SEVENZIP=${SEVENZIP:-/c/Program Files/7-Zip/7z.exe}

rm -rf InstallFiles WeldPortable Installer ./*.zip
mkdir -p InstallFiles

cp "$ExeDir/weld.exe" InstallFiles
cp ../LICENSE InstallFiles/LICENSE.txt

# The installer
"$ISCC" WeldInstaller.iss

# The portable version (Portable.cfg tells Weld to keep its settings in the
# same directory as weld.exe)
cp -r InstallFiles WeldPortable
echo 1 > WeldPortable/Portable.cfg
"$SEVENZIP" a -r "WeldPortable_$RELEASE_VER.zip" WeldPortable
