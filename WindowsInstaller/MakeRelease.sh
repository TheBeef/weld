#!/bin/bash
if [ $# -ne 4 ]; then
    echo "Usage (from Git Bash):"
    echo "    MakeRelease.sh <Version> <PathToExe> <QtDir> <MinGWBinDir>"
    echo "Example:"
    echo "    MakeRelease.sh 1.0.0.0 ../Project/release \\"
    echo "            C:/Qt/6.4.2/mingw_64 C:/Qt/Tools/mingw1120_64/bin"
    echo "Note: Version number should be ww.xx.yy.zz"
    echo "WHERE:"
    echo "  ww -- Major"
    echo "  xx -- Minor"
    echo "  yy -- Rev"
    echo "  zz -- Patch"
    echo
    echo "Makes Installer/WeldSetup_<Version>.exe and"
    echo "WeldPortable_<Version>.zip.  MinGWBinDir must be the compiler"
    echo "weld.exe was built with."
    echo "Needs: Inno Setup 6 and 7-Zip"
    exit 1
fi

set -e

export RELEASE_VER=$1
ExeDir=$(realpath "$2")
QtDir=$(realpath "$3")
MinGWDir=$(realpath "$4")
cd "$(dirname "$0")"

# These can be set to use ones installed somewhere else
ISCC=${ISCC:-/c/Program Files (x86)/Inno Setup 6/ISCC.exe}
SEVENZIP=${SEVENZIP:-/c/Program Files/7-Zip/7z.exe}

rm -rf InstallFiles WeldPortable Installer ./*.zip
mkdir -p InstallFiles/platforms InstallFiles/styles

cp "$ExeDir/weld.exe" InstallFiles
cp "$QtDir/bin/Qt6Core.dll" InstallFiles
cp "$QtDir/bin/Qt6Gui.dll" InstallFiles
cp "$QtDir/bin/Qt6Widgets.dll" InstallFiles
cp "$QtDir/plugins/platforms/qwindows.dll" InstallFiles/platforms
# The name of the style depends on the version of Qt
cp "$QtDir"/plugins/styles/*.dll InstallFiles/styles
cp "$MinGWDir/libstdc++-6.dll" InstallFiles
cp "$MinGWDir/libgcc_s_seh-1.dll" InstallFiles
cp "$MinGWDir/libwinpthread-1.dll" InstallFiles
cp ../LICENSE InstallFiles/LICENSE.txt

# The installer
"$ISCC" WeldInstaller.iss

# The portable version (Portable.cfg tells Weld to keep its settings in the
# same directory as weld.exe)
cp -r InstallFiles WeldPortable
echo 1 > WeldPortable/Portable.cfg
"$SEVENZIP" a -r "WeldPortable_$RELEASE_VER.zip" WeldPortable
