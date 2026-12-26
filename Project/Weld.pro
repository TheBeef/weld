#*******************************************************************************
# FILENAME:
#    Weld.pro
#
# PROJECT:
#    Weld
#
# FILE DESCRIPTION:
#    The qmake project file for the Qt version of Weld.
#
#    Build with:
#        cd Project
#        qmake6 Weld.pro
#        make
#
# COPYRIGHT:
#    Copyright 2026 by Paul Hutchinson
#
#*******************************************************************************

QT += core gui widgets
TEMPLATE = app
TARGET = weld
CONFIG += c++17 warn_on

# All includes are from "src"
INCLUDEPATH += ../src

# Keep generated files out of the source tree
OBJECTS_DIR = build/obj
MOC_DIR = build/moc
UI_DIR = build/ui
RCC_DIR = build/rcc

#### Program (no GUI framework code) ####
HEADERS += \
    ../src/App/App.h \
    ../src/App/Dialogs/Dialog_Commit.h \
    ../src/App/Dialogs/Dialog_NewDiff.h \
    ../src/App/Dialogs/Dialog_NewVersionCheck.h \
    ../src/App/Dialogs/Dialog_Patch.h \
    ../src/App/Dialogs/Dialog_Prefs.h \
    ../src/App/Doc.h \
    ../src/App/DirDiff.h \
    ../src/App/FileDiff.h \
    ../src/App/MainWindow.h \
    ../src/App/TextFile.h \
    ../src/App/VCView.h \
    ../src/App/VersionCheckSystem.h \
    ../src/App/WebRequest.h \
    ../src/Diff/DiffChunk.h \
    ../src/Diff/Differ.h \
    ../src/Diff/Merger.h \
    ../src/Diff/Myers.h \
    ../src/Diff/PatchFile.h \
    ../src/Diff/UnifiedDiff.h \
    ../src/DirCompare/DirCompare.h \
    ../src/DirCompare/FileState.h \
    ../src/Filters/Filters.h \
    ../src/OS/OSFile.h \
    ../src/OS/OSProcess.h \
    ../src/OS/OSSocket.h \
    ../src/Session/Session.h \
    ../src/Settings/Settings.h \
    ../src/VC/VC.h \
    ../src/VFS/VFS.h \
    ../src/VFS/VirtualFolder.h

SOURCES += \
    ../src/App/App.cpp \
    ../src/App/Dialogs/Dialog_Commit.cpp \
    ../src/App/Dialogs/Dialog_NewDiff.cpp \
    ../src/App/Dialogs/Dialog_NewVersionCheck.cpp \
    ../src/App/Dialogs/Dialog_Patch.cpp \
    ../src/App/Dialogs/Dialog_Prefs.cpp \
    ../src/App/Doc.cpp \
    ../src/App/DirDiff.cpp \
    ../src/App/FileDiff.cpp \
    ../src/App/MainWindow.cpp \
    ../src/App/TextFile.cpp \
    ../src/App/VCView.cpp \
    ../src/App/VersionCheckSystem.cpp \
    ../src/App/WebRequest.cpp \
    ../src/Diff/DiffChunk.cpp \
    ../src/Diff/Differ.cpp \
    ../src/Diff/Merger.cpp \
    ../src/Diff/Myers.cpp \
    ../src/Diff/PatchFile.cpp \
    ../src/Diff/UnifiedDiff.cpp \
    ../src/DirCompare/DirCompare.cpp \
    ../src/Filters/Filters.cpp \
    ../src/Session/Session.cpp \
    ../src/Settings/Settings.cpp \
    ../src/VC/VC.cpp \
    ../src/VC/VC_Bazaar.cpp \
    ../src/VC/VC_CVS.cpp \
    ../src/VC/VC_Darcs.cpp \
    ../src/VC/VC_Git.cpp \
    ../src/VC/VC_Mercurial.cpp \
    ../src/VC/VC_SVN.cpp \
    ../src/VFS/PatchFolder.cpp \
    ../src/VFS/VFS.cpp \
    ../src/VFS/VirtualFolder.cpp

#### Operating system layer ####
SOURCES += ../src/OS/OSPath.cpp
unix {
    SOURCES += \
        ../src/OS/POSIX/POSIX_File.cpp \
        ../src/OS/POSIX/POSIX_Process.cpp \
        ../src/OS/POSIX/POSIX_Socket.cpp \
        ../src/UI/QT/QT_FolderDialog.cpp
}
win32 {
    HEADERS += ../src/OS/Win/Win_Str.h
    SOURCES += \
        ../src/OS/Win/Win_File.cpp \
        ../src/OS/Win/Win_Process.cpp \
        ../src/OS/Win/Win_Socket.cpp \
        ../src/OS/Win/Win_Str.cpp \
        ../src/UI/QT/Win/QT_Win_FolderDialog.cpp
    # shell32: CommandLineToArgvW(), SHCreateItemFromParsingName()
    # ole32/uuid: the Windows folder dialog (COM)
    # ws2_32: sockets (the new version check)
    LIBS += -lshell32 -lole32 -luuid -lws2_32
    # Use the wide (W) versions of the Windows API
    DEFINES += UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX
    # The icon for weld.exe (Explorer, shortcuts, and the installer)
    RC_ICONS = ../src/UI/QT/Icons/weld/weld.ico
}

#### GUI API (framework independent headers) ####
HEADERS += \
    ../src/UI/UICommands.h \
    ../src/UI/UICommitDialog.h \
    ../src/UI/UIControl.h \
    ../src/UI/UIDialogs.h \
    ../src/UI/UIDirDiffView.h \
    ../src/UI/UIFileDiffView.h \
    ../src/UI/UIMainWindow.h \
    ../src/UI/UIMessageBar.h \
    ../src/UI/UINewDiffDialog.h \
    ../src/UI/UINewVersionCheckDialog.h \
    ../src/UI/UIPatchDialog.h \
    ../src/UI/UIPrefsDialog.h \
    ../src/UI/UISystem.h \
    ../src/UI/UIVCView.h

#### Qt GUI ####
HEADERS += \
    ../src/UI/QT/QT_Colors.h \
    ../src/UI/QT/QT_CommitDialog.h \
    ../src/UI/QT/QT_Control.h \
    ../src/UI/QT/QT_DirDiffView.h \
    ../src/UI/QT/QT_FDChunkMap.h \
    ../src/UI/QT/QT_FDLinkMap.h \
    ../src/UI/QT/QT_FDSplitter.h \
    ../src/UI/QT/QT_FDTextEdit.h \
    ../src/UI/QT/QT_FileDiffView.h \
    ../src/UI/QT/QT_FolderDialog.h \
    ../src/UI/QT/QT_Icons.h \
    ../src/UI/QT/QT_MainWindow.h \
    ../src/UI/QT/QT_MessageBar.h \
    ../src/UI/QT/QT_NewDiffDialog.h \
    ../src/UI/QT/QT_NewVersionCheckDialog.h \
    ../src/UI/QT/QT_PatchDialog.h \
    ../src/UI/QT/QT_PrefsDialog.h \
    ../src/UI/QT/QT_VCView.h

SOURCES += \
    ../src/UI/QT/QT_Colors.cpp \
    ../src/UI/QT/QT_CommitDialog.cpp \
    ../src/UI/QT/QT_Control.cpp \
    ../src/UI/QT/QT_Dialogs.cpp \
    ../src/UI/QT/QT_DirDiffView.cpp \
    ../src/UI/QT/QT_FDChunkMap.cpp \
    ../src/UI/QT/QT_FDLinkMap.cpp \
    ../src/UI/QT/QT_FDSplitter.cpp \
    ../src/UI/QT/QT_FDTextEdit.cpp \
    ../src/UI/QT/QT_FileDiffView.cpp \
    ../src/UI/QT/QT_Icons.cpp \
    ../src/UI/QT/QT_Main.cpp \
    ../src/UI/QT/QT_MainWindow.cpp \
    ../src/UI/QT/QT_MessageBar.cpp \
    ../src/UI/QT/QT_NewDiffDialog.cpp \
    ../src/UI/QT/QT_NewVersionCheckDialog.cpp \
    ../src/UI/QT/QT_PatchDialog.cpp \
    ../src/UI/QT/QT_PrefsDialog.cpp \
    ../src/UI/QT/QT_System.cpp \
    ../src/UI/QT/QT_VCView.cpp

FORMS += \
    ../src/UI/QT/Forms/CommitDialog.ui \
    ../src/UI/QT/Forms/DirDiffView.ui \
    ../src/UI/QT/Forms/FileDiffView.ui \
    ../src/UI/QT/Forms/MainWindow.ui \
    ../src/UI/QT/Forms/NewDiffDialog.ui \
    ../src/UI/QT/Forms/NewVersionCheckDialog.ui \
    ../src/UI/QT/Forms/PatchDialog.ui \
    ../src/UI/QT/Forms/PrefsDialog.ui \
    ../src/UI/QT/Forms/VCView.ui

target.path = /usr/local/bin
INSTALLS += target

# Icons (the famfamfam Silk set, see src/UI/QT/Icons/silk/LICENSE.md)
RESOURCES += ../src/UI/QT/Icons/Icons.qrc
