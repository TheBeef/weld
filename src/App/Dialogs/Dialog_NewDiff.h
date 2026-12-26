/*******************************************************************************
 * FILENAME:
 *    Dialog_NewDiff.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the new comparison dialog.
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
#ifndef __DIALOG_NEWDIFF_H_
#define __DIALOG_NEWDIFF_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/UIMainWindow.h"
#include <string>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
typedef enum
{
    e_NewDiff_File=0,
    e_NewDiff_Folder,
    e_NewDiff_VC,
    e_NewDiff_Patch,            // Paths: the folder, the patch file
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
    std::string LastPatchFolderDir;
    std::string LastPatchFileDir;
};

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
bool RunNewDiffDialog(t_UIMainWindow *Win,struct NewDiffRequest &Req);

#endif   /* end of "#ifndef __DIALOG_NEWDIFF_H_" */
