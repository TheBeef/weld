/*******************************************************************************
 * FILENAME:
 *    MainWindow.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the main window controller.  It owns the UI main window
 *    and the documents in its tabs, handles the global commands and passes
 *    the rest to the current document.
 *
 * COPYRIGHT:
 *    Copyright 2026 by Paul Hutchinson
 *    Derived from Meld, Copyright (C) 2002-2006 Stephen Kennedy,
 *    2010-2026 Kai Willadsen.
 *
 *    This program is free software; you can redistribute it and/or modify
 *    it under the terms of the GNU General Public License as published by
 *    the Free Software Foundation; either version 2 of the License, or (at
 *    your option) any later version.
 *
 ******************************************************************************/
#ifndef __MAINWINDOW_H_
#define __MAINWINDOW_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "App/Doc.h"
#include "UI/UIMainWindow.h"
#include "UI/UIPrefsDialog.h"
#include <string>
#include <vector>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
/* Options for opening a file comparison */
struct FileDiffOptions
{
    std::string Labels[3];
    std::string MergeOutput;        // Save the middle pane here
    bool AutoMerge;
    bool PromptResolve;             // Ask to mark a VC conflict resolved
    std::vector<std::string> TempFiles; // Delete these when closed
    std::string TabLabel;
    class VCView *ParentVC;
};

class FileDiff;
class DirDiff;
class VCView;

/***  CLASS DEFINITIONS                ***/
class MainWindow
{
    public:
        bool ShowToolbar;
        bool ShowStatusbar;
        bool Fullscreen;
        bool LockScrolling;

        MainWindow();
        ~MainWindow();
        bool Init(void);
        void Show(void);
        t_UIMainWindow *GetUIWindow(void) {return UIWin;}

        FileDiff *OpenFileDiff(const std::vector<std::string> &Paths,
                const struct FileDiffOptions *Opts);
        DirDiff *OpenDirDiff(const std::vector<std::string> &Paths);
        DirDiff *OpenPatchDiff(const std::string &Folder,
                const std::string &PatchFile);
        VCView *OpenVCView(const std::string &Path);
        bool OpenPaths(const std::vector<std::string> &Paths);
        void NewComparison(void);
        void DoPreferences(e_UIPRD_PageType Page);

        bool HandleEvent(const struct UIMWEvent *Event);
        void UpdateCmdStates(void);
        void UpdateTabLabel(Doc *D);
        void SetStatus(const std::string &Text);
        void NotifyFileChanged(const std::string &Path,Doc *Source);
        void CloseDoc(Doc *D);
        bool CloseAll(void);
        void RebuildFilterMenus(void);
        void ApplySettingsToAll(unsigned int What);
        Doc *GetCurrentDoc(void);

    private:
        t_UIMainWindow *UIWin;
        std::vector<Doc *> Docs;
        Doc *CurrentDoc;
        bool ShuttingDown;          // Ignore UI events, we are being freed

        void AddDoc(Doc *D);
        bool HandleGlobalCmd(e_CmdType Cmd);
        void SaveWindowGeometry(void);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __MAINWINDOW_H_" */
