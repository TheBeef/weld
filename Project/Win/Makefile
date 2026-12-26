#*******************************************************************************
# FILENAME:
#    Makefile
#
# PROJECT:
#    Weld
#
# FILE DESCRIPTION:
#    The makefile for the native Win32 version of Weld (the GUI in
#    src/UI/Win32).  It builds a single weld.exe that only needs the DLLs
#    that come with Windows.
#
#    This uses the free MinGW-w64 version of GCC.  Any package that has g++,
#    windres, and make will do.  For example:
#        w64devkit -- https://github.com/skeeto/w64devkit (just unzip it)
#        MSYS2     -- https://www.msys2.org
#                     pacman -S mingw-w64-ucrt-x86_64-gcc make
#
#    Build with (from a prompt that has the compiler in the path):
#        cd Project\Win
#        make
#
#    Some packages call make "mingw32-make".  Add -j8 to build faster.
#    The program is put in build-win32/weld.exe
#
#    Targets:
#        all   -- Build weld.exe (the default)
#        clean -- Delete everything that was built
#
#    Options (add these to the command line):
#        DEBUG=1 -- Build with debug info and no optimizing
#        CROSS=x86_64-w64-mingw32- -- The start of the compiler's name, for
#                   building the Windows version on Linux
#
# COPYRIGHT:
#    Copyright 2026 by Paul Hutchinson
#
#*******************************************************************************

CROSS =
CXX = $(CROSS)g++
WINDRES = $(CROSS)windres

SRC = ../../src
BUILD = build-win32
TARGET = $(BUILD)/weld.exe

#### Options ####
ifdef DEBUG
OPT = -O0 -g
LINKOPT =
else
OPT = -O2
LINKOPT = -s
endif

# UNICODE: Use the wide (W) versions of the Windows API
# _WIN32_WINNT: Needs Windows 7 or later
DEFINES = -DUNICODE -D_UNICODE -DWIN32_LEAN_AND_MEAN -DNOMINMAX \
    -D_WIN32_WINNT=0x0601 -DWINVER=0x0601

# All includes are from "src"
CXXFLAGS = -std=c++17 -Wall -Wextra $(OPT) $(DEFINES) -I$(SRC) -MMD -MP

# -mwindows: This is a GUI program (don't open a console window)
# -static: Put the compiler's libraries in the .exe so no extra DLLs are needed
# --stack: The regular expressions in the C++ library use a lot of stack space
#          on long lines
LDFLAGS = -mwindows -static $(LINKOPT) -Wl,--stack,67108864

# These are all part of Windows
LIBS = -lcomctl32 -lgdiplus -lgdi32 -limm32 -lole32 -lshell32 -luuid \
    -luxtheme -lws2_32

#### Program (no GUI code) ####
SOURCES = \
    App/App.cpp \
    App/Dialogs/Dialog_Commit.cpp \
    App/Dialogs/Dialog_NewDiff.cpp \
    App/Dialogs/Dialog_NewVersionCheck.cpp \
    App/Dialogs/Dialog_Patch.cpp \
    App/Dialogs/Dialog_Prefs.cpp \
    App/Doc.cpp \
    App/DirDiff.cpp \
    App/FileDiff.cpp \
    App/MainWindow.cpp \
    App/TextFile.cpp \
    App/VCView.cpp \
    App/VersionCheckSystem.cpp \
    App/WebRequest.cpp \
    Diff/DiffChunk.cpp \
    Diff/Differ.cpp \
    Diff/Merger.cpp \
    Diff/Myers.cpp \
    Diff/PatchFile.cpp \
    Diff/UnifiedDiff.cpp \
    DirCompare/DirCompare.cpp \
    Filters/Filters.cpp \
    Session/Session.cpp \
    Settings/Settings.cpp \
    VC/VC.cpp \
    VC/VC_Bazaar.cpp \
    VC/VC_CVS.cpp \
    VC/VC_Darcs.cpp \
    VC/VC_Git.cpp \
    VC/VC_Mercurial.cpp \
    VC/VC_SVN.cpp \
    VFS/PatchFolder.cpp \
    VFS/VFS.cpp \
    VFS/VirtualFolder.cpp

#### Operating system layer ####
SOURCES += \
    OS/OSPath.cpp \
    OS/Win/Win_File.cpp \
    OS/Win/Win_Process.cpp \
    OS/Win/Win_Socket.cpp \
    OS/Win/Win_Str.cpp

#### Win32 GUI ####
SOURCES += \
    UI/Win32/W32_AboutDialog.cpp \
    UI/Win32/W32_Colors.cpp \
    UI/Win32/W32_Commands.cpp \
    UI/Win32/W32_CommitDialog.cpp \
    UI/Win32/W32_Common.cpp \
    UI/Win32/W32_Control.cpp \
    UI/Win32/W32_Dialog.cpp \
    UI/Win32/W32_DirDiffView.cpp \
    UI/Win32/W32_FDChunkMap.cpp \
    UI/Win32/W32_FDLinkMap.cpp \
    UI/Win32/W32_FDTextEdit.cpp \
    UI/Win32/W32_FileDiffView.cpp \
    UI/Win32/W32_FilterTable.cpp \
    UI/Win32/W32_Icons.cpp \
    UI/Win32/W32_InputDialog.cpp \
    UI/Win32/W32_Main.cpp \
    UI/Win32/W32_MainWindow.cpp \
    UI/Win32/W32_MessageBar.cpp \
    UI/Win32/W32_NewDiffDialog.cpp \
    UI/Win32/W32_NewVersionCheckDialog.cpp \
    UI/Win32/W32_PatchDialog.cpp \
    UI/Win32/W32_PrefsDialog.cpp \
    UI/Win32/W32_System.cpp \
    UI/Win32/W32_TabBar.cpp \
    UI/Win32/W32_TreeList.cpp \
    UI/Win32/W32_VCView.cpp

CPPOBJECTS = $(addprefix $(BUILD)/obj/,$(SOURCES:.cpp=.o))
RESOBJECT = $(BUILD)/obj/UI/Win32/W32_Weld.res.o
OBJECTS = $(CPPOBJECTS) $(RESOBJECT)
OBJDIRS = $(patsubst %/,%,$(sort $(dir $(OBJECTS))))
# This file is made after the directories are.  The objects need this instead
# of the directories because not all versions of make handle directories the
# same way on Windows.
DIRSMADE = $(BUILD)/dirs.txt

# What is built into the .exe by the resource file
RESOURCES = \
    $(SRC)/UI/Win32/W32_Resource.h \
    $(SRC)/UI/Win32/W32_Weld.manifest \
    $(SRC)/Version.h \
    $(wildcard $(SRC)/UI/QT/Icons/*.png) \
    $(wildcard $(SRC)/UI/QT/Icons/silk/*.png) \
    $(SRC)/UI/QT/Icons/weld/weld.ico

#### Commands ####
# On Windows make uses the command prompt if it can't find a UNIX style shell,
# so we need to support both.
ifeq ($(OS)$(findstring sh,$(notdir $(SHELL))),Windows_NTsh)
UNIXSHELL := $(shell echo '$$0')
else
UNIXSHELL := yes
endif
# The command prompt doesn't remove the quotes
ifeq ($(findstring ',$(UNIXSHELL)),)
MKDIR = mkdir -p $(1)
RMDIR = rm -rf $(1)
else
MKDIR = if not exist $(subst /,\,$(1)) mkdir $(subst /,\,$(1))
RMDIR = if exist $(subst /,\,$(1)) rmdir /s /q $(subst /,\,$(1))
endif

# Used to put more than one command in a $(foreach)
define NEWLINE


endef

#### Rules ####
.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(LDFLAGS) -o $@ $(OBJECTS) $(LIBS)

$(OBJECTS): $(DIRSMADE)

# These list the objects (instead of just using a % rule) so if a source file
# can't be found make says which one
$(CPPOBJECTS): $(BUILD)/obj/%.o: $(SRC)/%.cpp
	$(CXX) $(CXXFLAGS) -c -o $@ $<

$(RESOBJECT): $(SRC)/UI/Win32/W32_Weld.rc $(RESOURCES)
	$(WINDRES) -I$(SRC) -o $@ $<

# Changing this makefile rebuilds everything (the options may have changed)
$(DIRSMADE): Makefile
	$(foreach Dir,$(OBJDIRS),$(call MKDIR,$(Dir))$(NEWLINE))
	echo Directories made > $@

clean:
	$(call RMDIR,$(BUILD))

-include $(CPPOBJECTS:.o=.d)
