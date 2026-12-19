/*******************************************************************************
 * FILENAME:
 *    UIDialogs.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the API for the program's dialogs: new comparison,
 *    preferences, commit, format as patch and about.
 *
 * COPYRIGHT:
 *    Copyright 2026 by Paul Hutchinson
 *
 *    This program is free software; you can redistribute it and/or modify
 *    it under the terms of the GNU General Public License as published by
 *    the Free Software Foundation; either version 2 of the License, or (at
 *    your option) any later version.
 *
 ******************************************************************************/
#ifndef __UIDIALOGS_H_
#define __UIDIALOGS_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "Settings/Settings.h"
#include "UI/UIMainWindow.h"
#include <functional>
#include <string>
#include <vector>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
typedef enum
{
    e_NewDiff_File=0,
    e_NewDiff_Folder,
    e_NewDiff_VC,
    e_NewDiffMAX
} e_NewDiffType;

struct NewDiffRequest
{
    e_NewDiffType Type;
    bool ThreeWay;
    std::string Paths[3];
    /* The folder each "..." button starts in when its input is empty.
       Updated with the folders the user picks. */
    std::string LastFileDirs[3];
    std::string LastFolderDirs[3];
    std::string LastVCDir;
};

struct CommitRequest
{
    std::vector<std::string> Files;     // Files that will be committed
    std::string Message;                // In: prefill, Out: the message
    std::vector<std::string> History;   // Previous messages
    bool ShowMargin;
    int Margin;
};

/* Builds the patch text.  'Side' is 0 for left/middle or 1 for
   middle/right.  'Reverse' swaps the direction of the patch. */
typedef std::function<std::string(int Side,bool Reverse)> t_PatchMaker;

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
bool UIRunNewDiffDialog(t_UIMainWindow *Win,struct NewDiffRequest &Req);
bool UIRunPrefsDialog(t_UIMainWindow *Win,struct Settings &Prefs);
bool UIRunCommitDialog(t_UIMainWindow *Win,struct CommitRequest &Req);
void UIRunPatchDialog(t_UIMainWindow *Win,int NumPanes,
        t_PatchMaker MakePatch);
void UIShowAboutDialog(t_UIMainWindow *Win);

#endif   /* end of "#ifndef __UIDIALOGS_H_" */
